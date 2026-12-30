# NES emulator for the KEM (InfoNES)

Goal: run NES ROMs on the KEM, game on one screen + a HUD (console logo, title,
controls, score) on the other. Core is **InfoNES** (vendored in `infones/`, Apache 2.0 — see `infones/LICENSE`).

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
  or timing quirk in this build. Revisit later.
  It is not mapper 3 in general: Tetris (Tengen), also mapper 3, works.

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

## KEM device port (`infones/host/InfoNES_System_kem.cpp`) - WORKS ON HARDWARE
Ms. Pac-Man and Super Mario Bros. (both mapper 0) confirmed playable on the KEM on 2026-12-27,
Mario Bros. (mapper 0) and Tetris (Tengen, mapper 3) on 2026-12-29, both at 60 fps.

- **fb0** = NES game, 256x240 centered 1x. **fb1** = HUD, drawn once.
- **Input** = event0 via KEYMAP_GAME: 1=Up 2=Down 3=Left 4=Right 8=A 9=B 10=Select 11=Start;
  Page-2 (516) quits. Those 8 buttons glow green while a game runs. Remap in `main()`'s `nesbit[]`.
- **The panel only shows new pixels after `FBIOPAN_DISPLAY`.** Without it the game runs unseen.
  That ioctl blocks for about 36 ms, so a child process does it and the game keeps its speed.

| Measured on the KEM | |
|---|---|
| Uncapped, no refresh (first build) | 108-109 fps title, 102-104 in play |
| Uncapped, refresh in the same process | 22 fps |
| Uncapped, refresh in a child process | about 97 fps |
| Capped (default) | 60 fps, panel refreshes about 27 times/s |

### Build (Zig 0.17.1, from `infones/host`)
    zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -O2 -c armv5_sync.c -o armv5_sync.o
    zig c++ -target arm-linux-musleabi -mcpu=arm926ej_s -std=gnu++14 -O2 -static -s \
      -fno-sanitize=all -fno-strict-aliasing -fwrapv -fpermissive -w -I ../src \
      ../src/InfoNES.cpp ../src/InfoNES_Mapper.cpp ../src/InfoNES_pAPU.cpp ../src/K6502.cpp \
      InfoNES_System_kem.cpp armv5_sync.o -lm -o nes_kem.arm

### Run
Quiet the console first (see docs/KEM_NOTES.md), then:
`./nes_kem.arm mspacman.nes "521,113,59,182,119,523,234,514,115,158,114,513,352,139"`
Prints `fps:` and `screen:` lines. Set `NES_UNCAPPED=1` to measure maximum speed.
