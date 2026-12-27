import serial, sys, time
s = serial.Serial('/dev/ttyUSB0', 115200, timeout=0)
s.break_condition = True
print('Wire held low. Plug in KEM power now.')
while not s.in_waiting:
    time.sleep(0.001)
s.break_condition = False
end = time.time() + 20
while time.time() < end:
    s.write(b' \x03')
    d = s.read(4096)
    if d:
        sys.stdout.write(d.decode('latin1'))
        sys.stdout.flush()
    time.sleep(0.01)