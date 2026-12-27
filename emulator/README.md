# NES emulator for the KEM (InfoNES)

Goal: run NES ROMs on the KEM, game on one screen + a HUD (console logo, title,
controls, score) on the other. Core is **InfoNES** (vendored in `infones/`, GPL — see LICENSE).

## Status (2026-12-27, cloud)
- **Works.** Ms. Pac-Man (mapper 0 / NROM) boots and renders cleanly, verified
  headless in the cloud (title screen, correct colors, RGB555->RGB24 pipeline right).
- Cross-compiles for the KEM: `arm-linux-gnueabi-g++ -O2 -march=armv5te -static -fcommon`
  → ~633KB static EABI5 binary. (Needs the C++ cross-compiler: `g++-arm-linux-gnueabi`.)

## The one integration gotcha (already fixed in the harness)
InfoNES needs **`InfoNES_Init()` called before `InfoNES_Load()`**. It sets up the 6502
opcode tables and the scanline/VBLANK table. Skip it and the CPU never executes and
VBLANK never fires — screen stays black, PPU rendering never enables. See
`host/InfoNES_System_host.cpp`.

## Known issue
- **Ultimate Frogger Champion (mapper 3 / CNROM, unlicensed):** CPU runs (RAM active)
  but never enables PPU rendering — stays black. Likely an unlicensed-ROM / bus-conflict
  or timing quirk in this build. Mapper-0 games are the safe target. Revisit later.

## Headless harness (`host/InfoNES_System_host.cpp`)
Boots a ROM, runs N frames, dumps PPM snapshots + non-black pixel counts — used to
verify a ROM works before touching hardware. Build:
`g++ -O2 -fcommon -w -I src src/InfoNES.cpp src/InfoNES_Mapper.cpp src/InfoNES_pAPU.cpp src/K6502.cpp host/InfoNES_System_host.cpp -o nes_host`
ROMs are NOT in the repo (copyright) — supply your own `.nes` (owned dumps / homebrew).

## NEXT (needs Claude Code + hardware)
1. **KEM port** — write `InfoNES_System_kem.cpp`: render WorkFrame (256x240 RGB555)
   scaled onto fb0 (320x480, 24bpp; rotate/scale to fit), input via event0 using
   KEYMAP_GAME -> NES pad (A,B,Select,Start,Up,Down,Left,Right over 8 of the buttons),
   fb1 = HUD (console logo + ROM title + control legend; live score is per-game RAM, later).
2. **On-device speed test** — the real unknown. NES at full speed on 300MHz ARMv5 is the
   stress case. Expect to need frameskip and/or audio off (`InfoNES_SoundOutput` is already
   a no-op in the harness). Measure FPS on the KEM, tune from there.
3. Pick the NES pad -> KEM button mapping and the screen fit (likely rotate 90° since NES
   is landscape and the panels are portrait).

## KEM device port (`host/InfoNES_System_kem.cpp`) — READY TO TEST
Written and built for ARMv5 (`nes_kem.arm`, ~637KB). Verified in cloud: compiles,
HUD panel renders correctly, game-blit uses the same RGB555->24bpp path proven by
the Ms. Pac-Man screenshot. NOT yet run on hardware.

- **fb0** = NES game, 256x240 centered 1x, direct 24bpp blit.
- **fb1** = HUD (NES logo + ROM title + control legend), drawn once.
- **Input** = /dev/input/event0 via KEYMAP_GAME. Default map: 1=Up 2=Down 3=Left
  4=Right 8=A 9=B 10=Select 11=Start; Page-2 (516) quits. Remap in `main()`'s
  `nesbit[]` table on hardware as needed.
- **`InfoNES_Wait()` is a no-op on purpose** — runs uncapped so the fps line prints
  max speed. Once we know it's playable, add a 60fps cap there.

### Build (device)
`arm-linux-gnueabi-g++ -O2 -march=armv5te -static -fcommon -fpermissive -w -I ../src ../src/InfoNES.cpp ../src/InfoNES_Mapper.cpp ../src/InfoNES_pAPU.cpp ../src/K6502.cpp InfoNES_System_kem.cpp -lm -o nes_kem.arm`
(needs `gfx.h` + `_pal.inc`, both in `host/`). Or just use the prebuilt `host/nes_kem.arm`.

### Speed test
1. Copy `nes_kem.arm` + a `.nes` to `/var/volatile/flash2/` on the KEM (same partition
   as the games — NOT flash, it's nearly full).
2. Quiet the console first (per KEM_NOTES: kill launch.sh, killall buttons/ledctl, dmesg -n 1).
3. Run: `./nes_kem.arm mspacman.nes "521,113,59,182,119,523,234,514,115,158,114,513,352,139"`
4. Read the `fps:` lines it prints each second. ~60 = perfect; 30-ish = playable with a cap;
   single digits = needs frameskip / optimization. Report the number.
