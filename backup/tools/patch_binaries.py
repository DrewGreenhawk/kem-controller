#!/usr/bin/env python3
"""Recreate the patched binaries from the originals. Checks MD5s before and after.
  patch_binaries.py swarm bin/swarm2.arm out     -> bin/swarm2_led.arm (reports mispresses)
  patch_binaries.py doom backup/originals/doom.arm out
                                                 -> bin/doom.arm (buttons 8/9 strafe)
"""
import hashlib, struct, sys

def swarm(d):
    # Replace one instruction (life lost on a wrong press) with a jump to new code
    # in the padding after the text segment: write(1, &lane, 1), then jump back.
    po, pn = struct.unpack_from('<I', d, 28)[0], struct.unpack_from('<H', d, 44)[0]
    for i in range(pn):
        p = struct.unpack_from('<8I', d, po + 32 * i)
        if p[0] == 1 and p[6] & 1:
            break
    cave = (p[2] + p[4] + 15) & ~15
    off = cave - p[2] + p[1]
    br = lambda a, t: 0xea000000 | (((t - a - 8) >> 2) & 0xffffff)
    w = [0xe58d8000,   # str r8,[sp]     lane, 0..13
         0xe3a00001,   # mov r0,#1       stdout
         0xe1a0100d,   # mov r1,sp
         0xe3a02001,   # mov r2,#1
         0xe3a07004,   # mov r7,#4       write
         0xef000000,   # svc #0
         0xe2455001]   # sub r5,r5,#1    the replaced instruction
    w.append(br(cave + 4 * len(w), 0x10718))
    code = struct.pack('<%dI' % len(w), *w)
    assert not any(d[off:off + len(code)]), 'no room'
    d[off:off + len(code)] = code
    struct.pack_into('<I', d, 0x714, br(0x10714, cave))
    n = cave + len(code) - p[2]
    struct.pack_into('<II', d, po + 32 * i + 16, n, n)

def doom(d):
    for off, old, new in ((0x5d44, 0x2e, 0xa1), (0x5d4c, 0x2c, 0xa0)):
        assert d[off] == old
        d[off] = new

JOBS = {'swarm': (swarm, 'ab037e63e76978ca6ab7fbf56f10f617', 'd547c6cd2f8eb36599dd6348a3ea8cca'),
        'doom': (doom, '111c04b0c74ee5b17b9ff7bea1b6d1e1', 'bd6e278181f05e63d11f6f08dfc00996')}
if len(sys.argv) != 4 or sys.argv[1] not in JOBS:
    sys.exit(__doc__)
fn, before, after = JOBS[sys.argv[1]]
d = bytearray(open(sys.argv[2], 'rb').read())
if hashlib.md5(d).hexdigest() != before:
    sys.exit('input is not the expected original (md5 %s)' % before)
fn(d)
if hashlib.md5(d).hexdigest() != after:
    sys.exit('result does not match the known patched binary')
open(sys.argv[3], 'wb').write(d)
print('ok', after)
