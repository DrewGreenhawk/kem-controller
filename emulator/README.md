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
