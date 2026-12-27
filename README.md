# kem-controller

Custom firmware, games, and splash for a repurposed **Cisco CP-8800-V-KEM**
(dual-screen key expansion module, hostname `dvf9918`, DSPG DVF99 SoC,
ARMv5 ARM926EJ-S ~300MHz, embedded Linux 3.4, BusyBox 1.23.1).

Shared source of truth between two agents:
- **Chat (cloud):** writes/tests game logic + graphics + splash (no hardware access).
- **Claude Code (Drew's PC):** deploys over serial (COM7), hardware-tests, owns the
  live "twinkle" build, `ledctl`, and the patched stock binaries.

## Layout
- `src/`      C source + shared headers (`gfx.h`, `*_core.h`) + host/logic tests
- `src/gen/`  splash frame generators (Python)
- `bin/`      cross-compiled ARM binaries (`arm-linux-gnueabi`, static)
- `kem_led/`  button LED library, `ledctl` (source + ARM binary), tests
- `deploy/`   launcher, deploy script, serial sender, splash LED-sweep snippet
- `docs/`     `KEM_NOTES.md` (device internals, LED/GPIO map, rules), `GAMES.md`
- `kem_color_deploy_twinkle.tar.gz`  complete bundle to send to the device (also holds `doom` and the splash frames)

## Build
`arm-linux-gnueabi-gcc -O2 -march=armv5te -static -fcommon <src> -lm -o <out>.arm`
Host logic tests: `gcc -O2 -fcommon -DHOST_BUILD ...`

## Games
Lights Out and Simon — see `docs/GAMES.md`. Sidecar Hero (rhythm) in `src/swarm2.c`.
