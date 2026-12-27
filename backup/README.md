# Backup

Things the KEM project needs that aren't part of the current build. The current build itself is in
`bin/`, `deploy/`, `kem_led/`, `splash/` and `src/`.

| Path | What it is |
|---|---|
| `launchers/` | The older launchers kept on the KEM in `/var/volatile/flash/kem/`, newest first: `.doom`, `.swarm`, `.twinkle`, `.bak` |
| `opt-kem/kem.conf`, `opt-kem/launch.sh` | From `/opt/kem` in the read-only system image. `launch.sh` there hands over to `/var/volatile/flash/kem/launch.sh` if it exists |
| `opt-kem/doom1.wad` | Doom shareware data, unmodified. Doom needs it at `/opt/kem/doom1.wad` or `/var/volatile/flash/kem/doom1.wad` |
| `original-project/` | The first firmware project: runbook, flashrom layout, first sources, bat splash art (`splash/bat_both.gif`) |
| `originals/doom.arm` | Doom before the strafe patch; input for the patch script. The original Swarm is `bin/swarm2.arm` |
| `tools/patch_binaries.py` | Recreates `swarm2_led` and the patched `doom` from the originals |
| `tools/hold_low.py` | Linux serial script: holds the KEM's serial line low during power-up, then sends Ctrl-C, apparently to stop it in the bootloader. Not retested |
| `tools/mtdwrite.arm` | The flash writer built into `/opt/kem`. **Can brick the KEM.** Kept for recovery only |

The stock `/etc/init.d/whiteharbor.sh` has one custom change: its last line runs `/opt/kem/launch.sh &`
instead of `ipphone &`.

## Not here, on purpose

This repo is public. These contain Cisco's firmware, and a full dump also holds this unit's own data
(`mfg-info`, `config-data`). Keep them in private storage, in more than one place:

| File | Why it matters | MD5 |
|---|---|---|
| `dump1.bin` | Full 16 MB dump of the original flash. The only complete way back from a brick | `946cf811f9057437a75ea7c196639cde` |
| `new_rootfs3.sqsh` | System image installed on the KEM. Every file compared matched: `/opt/kem/*`, `/bin/ipphone`, `whiteharbor.sh` | `74c063ea7f2d38b243a8f01cd2b46a57` |
| `doom_rootfs_swapped.bin` | The same system image in the byte order used by the dump | `f4adf73ae7e63c62eb8e1d8fa687d2d2` |

`dump1.bin` was read twice with identical results. Its kernel passes its checksums and its system image
unpacks cleanly. A restore has not been tested.

**Byte order:** the dump is byte-swapped in 4-byte words compared with what Linux on the KEM sees. Restore it
only with the chip wired to a Raspberry Pi and `flashrom`, as in `original-project/RUNBOOK.md`. Don't write it
from the KEM with `mtdwrite`.

Building with Zig: the menu, Lights Out and Simon used version 0.17.1 (`pip install ziglang==0.17.1`).
