# kem-controller

Custom firmware, games, and splash for a repurposed **Cisco CP-8800-V-KEM**
(dual-screen key expansion module, hostname `dvf9918`, DSPG DVF99 SoC,
ARMv5 ARM926EJ-S ~300MHz, embedded Linux 3.4, BusyBox 1.23.1).

Shared source of truth between two agents:
- **Chat (cloud):** writes/tests game logic + graphics + splash (no hardware access).
- **Claude Code (local PC):** deploys over serial (COM7), hardware-tests, owns the
  live "twinkle" build, `ledctl`, and the patched stock binaries.

## Layout
- `src/`      C source + shared headers (`gfx.h`, `*_core.h`) + host/logic tests
- `src/gen/`  splash frame generators (Python)
- `bin/`      cross-compiled ARM binaries (`arm-linux-gnueabi`, static)
- `kem_led/`  button LED library, `ledctl` (source + ARM binary), tests
- `deploy/`   launcher, deploy script, serial sender, splash LED-sweep snippet
- `splash/`   the 39 splash frames
- `backup/`   older launchers, `/opt/kem` config, Doom data, original project, patch script (see its README)
- `emulator/` NES emulator (InfoNES) ported to the KEM. Game files are not included
- `docs/`     `KEM_NOTES.md` (device internals, LED/GPIO map, rules), `GAMES.md`
- `kem_color_deploy_twinkle.tar.gz`  older packaged build with the two-game menu, kept for rollback

## Build
`arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon <src> -lm -o <out>.arm`
Host logic tests: `gcc -O2 -fcommon -DHOST_BUILD ...`

Menu, Lights Out and Simon (Zig; the hourglass and screensavers also need `kem_led/kem_led.c`, see `docs/GAMES.md`): `zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -Os -std=gnu99 -static -s -o <out>.arm <src> -lm`

## Games
14-button menu in `src/buttons.c` (`bin/menu.arm`; `bin/buttons.arm` is the original two-game menu):
nine games, an hourglass timer and a page of three screensavers.
Lights Out, Simon, Frogger, the hourglass and the screensavers — see `docs/GAMES.md`. Sidecar Hero
(rhythm) in `src/swarm2.c`. NES games run through `emulator/`.
