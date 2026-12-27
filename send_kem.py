#!/usr/bin/env python3
# Reliable chunked serial push to the KEM shell -- Windows/COM version.
# Usage (PowerShell):  python send_kem.py COM7 kem_color_deploy.tar.gz
# Each chunk is md5-verified on the KEM; dropped chunks auto-resend.
import serial, time, sys, hashlib, re

PORT   = sys.argv[1] if len(sys.argv) > 1 else "COM7"
SRC    = sys.argv[2] if len(sys.argv) > 2 else "kem_color_deploy.tar.gz"
BAUD   = 115200
DST    = "/tmp/rootfs.sqsh"
CHUNK  = 8192          # bytes per chunk
PAD    = 128           # newline padding after each chunk (drop cushion)
PACE_B = 256           # write block size
PACE_S = 0.004         # sleep between write blocks
RETRIES= 8

data = open(SRC, "rb").read()
n = len(data)
full_md5 = hashlib.md5(data).hexdigest()
print("port %s  file: %d bytes  md5 %s" % (PORT, n, full_md5))

s = serial.Serial(PORT, BAUD, timeout=2)
time.sleep(0.3); s.reset_input_buffer()

def send_line(line):
    s.write(line.encode() + b"\n"); s.flush()

def read_for(substr, timeout):
    buf = b""; t = time.time()
    pat = substr.encode() if isinstance(substr, str) else substr
    while time.time() - t < timeout:
        r = s.read(512)
        if r:
            buf += r
            if pat in buf:
                return buf
    return buf

# wake + raw mode + fresh dest
send_line("")
time.sleep(0.4); s.reset_input_buffer()
send_line("stty raw -echo; rm -f %s /tmp/c; echo RDY%d" % (DST, 0))
if b"RDY0" not in read_for("RDY0", 5):
    print("no RDY from shell - is the KEM at a prompt and PuTTY closed?"); sys.exit(1)

sent = 0
for off in range(0, n, CHUNK):
    chunk = data[off:off+CHUNK]
    clen = len(chunk)
    cmd5 = hashlib.md5(chunk).hexdigest()
    ok = False
    for attempt in range(RETRIES):
        s.reset_input_buffer()
        send_line("dd of=/tmp/c bs=1 count=%d 2>/dev/null; md5sum /tmp/c" % clen)
        time.sleep(0.4)
        i = 0
        while i < clen:
            s.write(chunk[i:i+PACE_B]); s.flush()
            i += PACE_B
            time.sleep(PACE_S)
        s.write(b"\n" * PAD); s.flush()          # drop cushion -> dd always completes
        buf = read_for(cmd5, 15)
        if cmd5.encode() in buf:
            send_line("cat /tmp/c >> %s" % DST)
            time.sleep(0.1)
            ok = True
            break
        # else retry this chunk
    if not ok:
        print("\nCHUNK FAILED at offset %d after %d tries - aborting" % (off, RETRIES)); sys.exit(2)
    sent += clen
    pct = 100*sent//n
    sys.stdout.write("\r  %d/%d bytes (%d%%)" % (sent, n, pct)); sys.stdout.flush()

print("\nall chunks sent, verifying whole file on KEM...")
s.reset_input_buffer()
send_line("stty sane; md5sum %s" % DST)
buf = read_for(full_md5, 30)
if full_md5.encode() in buf:
    print("SUCCESS - full file verified on KEM (%s)" % full_md5)
else:
    m = re.search(rb"([0-9a-f]{32})", buf)
    got = m.group(1).decode() if m else "???"
    print("MISMATCH - KEM has %s, expected %s" % (got, full_md5))
    print("(rerun the script; it re-sends from scratch)")
s.close()
