# KEM Custom Firmware — Build & Flash Runbook

## What this is
Repurposes the Cisco CP-8800-V-KEM (DVF99 / Linux 3.4) into:
- A spinning red bat splash on both screens at boot
- A button screen: press a key -> it lights up (macropad/notification)
- "Swarm" game (launched by one key): colored balls fall down per-key columns,
  hit the column's key as the ball reaches the timing line; miss = lose a life.

Only the **rootfs** is modified. U-Boot and the kernel are left byte-for-byte
original, so any signature/secure-boot check is never triggered.

## Files
- new_full.bin      - full 16MB image, rootfs region swapped in (ready to flash)
- kem.layout        - flashrom layout; writes ONLY the rootfs region
- src/              - gfx.h, swarm.c, buttons.c, fbsplash.c (cross-compile sources)
- stage/opt/kem/    - the on-device payload (binaries, splash frames, launcher)

## Toolchain
arm-linux-gnueabi-gcc -march=armv5te -static   (ARMv5, soft-float, EABI5)

## Flash (chip off-board, wired to the Pi on spidev0.1)
    sudo flashrom -p linux_spi:dev=/dev/spidev0.1,spispeed=1000 \
         --layout kem.layout --image rootfs -w new_full.bin
Then resolder U4 (pin 1 at the dot) and boot.

## Confirm at first boot (UART console, 115200 on J1)
The build uses assumptions that must be checked on real hardware:
1. Screen geometry:   run `fbset`  -> confirm xres/yres/bpp.
   If not 320x960 RGB565, re-render splash + rebuild (sizes are parameters).
2. Framebuffer order: if splash colors look swapped, flip R/B in the renderer.
3. Landscape edge:    if Swarm is upside-down, set SWARM_FLIP=1 in launch.sh.
4. Key codes:         `cat /dev/input/event0 | hexdump` while pressing each key,
   record the keycodes, put them (in column order) in kem.conf KEYMAP=,
   set NCOLS and SWARM_KEY.

## Recovery
Your original dump (dump1.bin) is the full backup. To restore:
    sudo flashrom -p linux_spi:dev=/dev/spidev0.1,spispeed=1000 -w dump1.bin
