# KEM project notes (handoff)

Written 2026-12-26 from the Claude Code session logs, the project files and the saved notes. Covers the work done that day: deploying the color UI, mapping the button LEDs, and lighting the menu, Swarm and Doom. The custom firmware, games and splash already existed, and how they were made is not covered here.

## Update 2026-12-29: 14-button menu, Frogger, screensavers, hourglass timer

Installed on the KEM. The user tried each piece from RAM, then confirmed the final build after a power cycle.

- The menu is no longer mirrored: each of the 14 side buttons has its own slot. 10-12 are free.

| Button | Opens | Exit code |
|---|---|---|
| 1 | Lights Out | 44 |
| 2 | Simon | 45 |
| 3 | Sidecar Hero | 42 |
| 4 | Doom | 43 |
| 5 | Ms. Pac-Man | 46 |
| 6 | Super Mario Bros. | 47 |
| 7 | Tetris (Tengen) | 48 |
| 8 | Mario Bros. | 49 |
| 9 | Frogger | 50 |
| 13 | Hourglass timer | 51 |
| 14 | Screensavers page: 1 Matrix, 2 Lava Lamp, 3 Bat Colony, 14 or Page 2 back | 52, 53, 54 |

- See `GAMES.md` for Frogger, the hourglass and the screensavers.
- New files in `/var/volatile/flash2`: `tetris.nes` and `mariobros.nes` (copyrighted, never commit). In its `kem/bin`: `frogger.arm`, `hourglass.arm`, `matrix.arm`, `lavalamp.arm`, `batcolony.arm`. `flash2` has 2.4 MB free.
- Rollback copies on the KEM: `menu.nine` with `launch.sh.nine` (games only, 1-9), and `menu.six` with `launch.sh.six` (mirrored six-game menu). Restore both files of a pair, then power-cycle:

```sh
cp /var/volatile/flash2/kem/bin/menu.nine /var/volatile/flash2/kem/bin/menu
cp /var/volatile/flash/kem/launch.sh.nine /var/volatile/flash/kem/launch.sh
```

Learned along the way:

- **Don't run `ledctl` for each LED update.** It turns every LED off when it starts, so the lights blink. Link `kem_led/kem_led.c` instead; it writes only what changed.
- The two panels share about 27 `FBIOPAN_DISPLAY` refreshes a second, so about 14 each when both move.
- There is no FPU. Per-pixel float math ran the first lava lamp at about 2 frames a second; integer math and drawing only changed pixels fixed it.
- Moving objects can step about 15 pixels per frame. Test for "would reach the target this step", not "is within N pixels", or they overshoot forever.
- `fopen` pulls in `malloc`, which Zig can't link here. Use `open`/`read`/`write`.
- The KEM has no `setsid`. A tar made on Windows loses the execute bits, so `chmod 755` after unpacking.
- To fake a button press for a test, write a 16-byte `input_event` to `/dev/input/event0` and follow it with a sync event (16 zero bytes). Without the sync, programs never see the press.
- Serial transfers slow down a lot while a program is drawing. Stop it first.

## Update 2026-12-29: Lights Out hard mode

Installed on the KEM. The user confirmed easy and hard from RAM, then confirmed it works after a power cycle.

- Page 1 now switches between easy and hard and deals a new puzzle. Page 2 still quits. See `GAMES.md` for the rules.
- Installed: `bin/lightsout.arm`, md5 `06b5ea955e8ff3c200d3ba00e38995bd`. It is 472 KB (was 33 KB) because it was built with GNU `arm-linux-gnueabi-gcc` instead of Zig. `flash2` has 2.8 MB free.
- The easy-only version (md5 `a18c68ab97db2965dd9f7a81377c3c4b`) is kept on the KEM as `lightsout.arm.easy`. To go back:

```sh
cp /var/volatile/flash2/kem/bin/lightsout.arm.easy /var/volatile/flash2/kem/bin/lightsout.arm
```

## Update 2026-12-27: NES games, six-game menu

- Menu rows 5 and 6 open NES games through the emulator in `emulator/` (see its README). Row 7 is free.

| Row | Buttons | Game | Exit code |
|---|---|---|---|
| 5 pink | 5 or 12 | Ms. Pac-Man | 46 |
| 6 red | 6 or 13 | Super Mario Bros. | 47 |

- On the KEM: `/var/volatile/flash2/nes_kem.arm`, `mspacman.nes` and `supermario.nes`. **The `.nes` files are copyrighted and must never be committed.**
- The game runs at 60 fps; the panel refreshes about 27 times a second. No sound.
- The panel shows new pixels only after `FBIOPAN_DISPLAY`, which blocks for about 36 ms.
- To go back to the four-game launcher: copy `launch.sh.four` over `launch.sh` and power-cycle.

## Update 2026-12-27: four-game menu

Installed on the KEM. The user confirmed the menu, games and splash sweep after a reboot. The Simon early-press fix was also confirmed after a reboot; the Lights Out win flash was confirmed from RAM, then installed.

- New menu (`src/buttons.c`, installed as `menu`): one color row per side button. Page 1 and Page 2 do nothing on the menu.

| Row | Buttons | Game | Exit code |
|---|---|---|---|
| 1 amber | 1 or 8 | Lights Out | 44 |
| 2 purple | 2 or 9 | Simon | 45 |
| 3 blue | 3 or 10 | Sidecar Hero | 42 |
| 4 green | 4 or 11 | Doom | 43 |
| 5-7 dark | 5-7 or 12-14 | Free for more games | - |

- Red LED sweep during the splash: 7 steps of 0.6 s (4.2 s). The splash takes 4.27 s uncached. The launcher waits for the sweep before starting twinkle.
- Lights Out flashes all 16 buttons green for 3 s on a win.
- Simon ignores presses made while the sequence plays; Page 2 still quits.
- The user wants the old launchers and `bin/swarm2` **kept on the KEM** for rollback. Don't delete them.
- **The KEM's `sleep` rejects fractions** (`sleep 0.25` fails at once). Use `usleep` with microseconds.
- Zig's `malloc` doesn't link for this ARMv5 target. Use static buffers.
- `kem_color_deploy_twinkle.tar.gz` is the older packaged build: it brings back the two-game menu. See "Full deploy procedure".

## Current state

The device is a Cisco KEM (key expansion module), hostname `dvf9918`, ARMv5, running custom firmware.

| Where | What the 16 button LEDs do | Status |
|---|---|---|
| Main menu | All lit, each jumping randomly between red, green and amber every 0.2-1.2 s | Confirmed after reboot |
| Swarm ("Sidecar Hero") | All green. A wrong press strobes all 16 red for 0.25 s, then back to green | Confirmed after reboot |
| Doom | Green = move, red = fire, amber = interact, rest dark | Lights confirmed in a trial, then installed |
| Doom strafing (buttons 8, 9) | Patched so they really strafe | Tested in an emulator. User said "perfect" after the install, but didn't specifically confirm strafing or a reboot |

Nothing is outstanding.

## Rules the user set

- No mtd or flash/erase commands, and don't touch the LCD pins (GPIOs 70 and 86 are LCD chip selects).
- Ordinary file copies to the flash partition were approved case by case. **Ask first each time.**
- What worked well: try changes from RAM (`/var/volatile/tmp`, cleared on reboot), let the user look, then ask before installing.

## Connecting

- Serial console on **COM7, 115200**, shell prompt `admin@dvf9918:~#`. Close PuTTY before using pyserial.
- The USB serial adapter dropped off Windows twice. If COM7 is missing, replug it.
- The console sometimes stalls or drops bytes. Send in small chunks and check md5 sums.
- The KEM has no `base64`, but has `hexdump`, `dd`, `md5sum` and `printf`.
- `send_kem.py COM7 <file>` sends a file in md5-checked chunks. It always lands at `/tmp/rootfs.sqsh`, whatever the file is.

## Boot sequence

1. `/etc/init.d/whiteharbor.sh` mounts `/dev/mtdblock9` (jffs2, 2 MB) at `/var/volatile/flash`, then runs `/opt/kem/launch.sh`.
2. The launcher in use is `/var/volatile/flash/kem/launch.sh`. It reads `/opt/kem/kem.conf`, runs the stock `/bin/ipphone` for 5 s, then kills it.
3. It mounts `/dev/mtdblock10` at `/var/volatile/flash2` and plays the 39-frame splash.
4. It loops on `menu`. Exit code 42 opens Swarm, 43 Doom, 44 Lights Out, 45 Simon; 46-54 are listed in the 14-button menu update above.

Don't add an `fbset` call: the 16bpp reset turned the color display gray.

## What is on the KEM

In `/var/volatile/flash2/kem/bin` (mtd10; put new games here):

| File | Purpose |
|---|---|
| `menu` | 14-button menu with a screensavers page (`bin/menu.arm`) |
| `menu.nine`, `menu.six` | Previous menus, for rollback |
| `lightsout.arm`, `simon.arm`, `frogger.arm` | Games |
| `hourglass.arm` | One-hour timer |
| `matrix.arm`, `lavalamp.arm`, `batcolony.arm` | Screensavers |
| `lightsout.arm.easy` | Previous Lights Out without hard mode, for rollback |

In `/var/volatile/flash/kem` (mtd9, 264 KB free at last check):

| File | Purpose |
|---|---|
| `launch.sh` | Current launcher: splash sweep, 14-button menu (falls back to `bin/buttons` if `menu` is missing) |
| `launch.sh.nine` | Previous: nine-game menu |
| `launch.sh.six` | Before that: six-game menu |
| `launch.sh.four` | Before that: four-game menu |
| `launch.sh.doom` | Before that: two-game menu with twinkle, Swarm and Doom lights |
| `launch.sh.swarm` | Before that: twinkle and Swarm lights |
| `launch.sh.twinkle` | Before that: twinkle only |
| `launch.sh.bak` | Original, no lights |
| `bin/ledctl` | LED tool |
| `bin/swarm2_led` | Patched Swarm (in use) |
| `bin/swarm2` | Original Swarm, same file as `bin/swarm2.arm`; the `.bak` and `.twinkle` launchers need it |
| `bin/doom` | Patched in place; there was no room for a second copy |
| `bin/buttons`, `bin/fbsplash` | Original two-game menu and splash player, unmodified |

To roll back, copy an older launcher over `launch.sh` and power-cycle, for example:

```sh
cp /var/volatile/flash/kem/launch.sh.doom /var/volatile/flash/kem/launch.sh
```

## What is on the PC

In `<project folder>`:

| File | Purpose |
|---|---|
| `kem_color_deploy_twinkle.tar.gz` | Previous full build, without the four-game menu, Lights Out, Simon or the sweep. md5 `68d585d3969dd8084a118f37513e9712` |
| `kem_color_deploy.tar.gz` | Older archive with the original `doom`. Deploying it removes the lighting, and its "all LEDs on" loop gets the inverted pins wrong. md5 `4a75acba4a846884979dc56d2c9c61aa` |
| `kem_led/` | LED driver (`kem_led.c/.h`), `ledctl` source and ARM binary, tests, Makefile |
| `send_kem.py` | Serial file sender |

This work now lives in the git repo. `src/` has source for the menu, Lights Out, Simon, `swarm2` and `fbsplash`; there is none for `doom`. `bin/doom.arm` is the patched Doom and `splash/` holds the splash frames.

## LED wiring

Each LED is red + green; both on = amber. On/off only, no fading was used. All 16 were confirmed by eye.

**Buttons 1-8: one GPIO per color** (`/sys/class/gpio/gpioN/value`, 1 = lit unless marked inverted)

| Button | Red | Green |
|---|---|---|
| 1 | 112 | 120 |
| 2 | 111 | 121 |
| 3 | 4 | 5 |
| 4 | 113 | 33 (inverted) |
| 5 | 6 (inverted) | 35 (inverted) |
| 6 | 46 | 63 |
| 7 | 108 | 109 |
| 8 | 72 | 137 |

Inverted means 0 = lit, 1 = dark.

**Buttons 9-14 and the page buttons: 16-bit shift register** (data 133, clock 129, latch 139)

| Button | Red bit | Green bit |
|---|---|---|
| 9 | 0 | 1 |
| 10 | 2 | 3 |
| 11 | 4 | 5 |
| 12 | 6 | 7 |
| 13 | 8 | 9 |
| 14 | 10 | 11 |
| Page 2 | 12 | 13 |
| Page 1 | 14 | 15 |

- To update: send bits 15 down to 0, pulsing the clock (1, 0) after each, then pulse the latch (1, 0).
- Every update sets all 16 bits, and the register can't be read back. It holds its last value.
- **Keep GPIOs 2 and 130 at 1.** 130 is probably the register's reset; the purpose of 2 is unknown.
- GPIOs 1 and 3 aren't in the stock LED table. Purpose unknown.
- The map came from the LED table in the stock `/bin/ipphone`.

## Button key codes

Input event codes, buttons 1 to 14 in order. Swarm lane 0 = button 1.

```
521,113,59,182,119,523,234,514,115,158,114,513,352,139
```

This is `KEYMAP_GAME` in `launch.sh`.

## ledctl

```sh
ledctl 4 amber 9 red page1 green   # set these, all others off
ledctl off
ledctl walk                        # each button red, green, amber
ledctl twinkle                     # until killed, then all off
swarm2_led N KEYMAP | ledctl swarm # green, strobes red on a mispress
```

- Only one program should drive the LEDs at a time. Starting `ledctl` turns every LED off first.
- Timing is set in `ledctl.c`: `STROBE_MS`, `STROBE_STEP_MS`, `TICK_MS` and `hold_ticks()`.
- It was built with Zig from pip (`ziglang`), run from inside `kem_led`. The Makefile's `arm-linux-gnueabi-gcc` build is untested.

```sh
zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -Os -std=gnu99 -Wall -Wextra -static -s -o ledctl ledctl.c kem_led.c
```

- `make test` runs the tests on the PC against a simulated KEM (run in WSL Ubuntu).

## Binary patches

**Swarm:** `swarm2_led` is `swarm2` with 33 bytes changed. On each wrong press (a key with no note in its hit zone) it writes one raw byte, the lane number 0-13, to stdout. Missed notes aren't reported. Scoring and lives matched the original in emulation.

- It fits only this exact build: `swarm2` md5 `ab037e63e76978ca6ab7fbf56f10f617`, patched `d547c6cd2f8eb36599dd6348a3ea8cca`.
- If Swarm is rebuilt from source, add this where a wrong press costs a life:

```c
unsigned char b = lane;   /* 0-13 */
write(1, &b, 1);
```

**Doom:** two bytes changed, because buttons 8 and 9 sent `.` and `,`, which aren't this build's strafe keys.

| File offset | Button | Old | New |
|---|---|---|---|
| `0x5d44` | 8 | `0x2e` | `0xa1` (strafe right) |
| `0x5d4c` | 9 | `0x2c` | `0xa0` (strafe left) |

Original md5 `111c04b0c74ee5b17b9ff7bea1b6d1e1`, patched `bd6e278181f05e63d11f6f08dfc00996`.

## Doom controls

| Color | Buttons |
|---|---|
| Green | 14 forward, 13 back, 7 turn left, 6 turn right, 9 strafe left, 8 strafe right |
| Red | 5 fire |
| Amber | 12 use/open, 4 change weapon, 1 menu, 11 yes |
| Dark | 2, 3, 10 (unused) and both page buttons (one quits Doom instantly) |

## Full deploy procedure

Only needed to reinstall everything. Installs the current build from the repo. `deploy/deploy.sh` only copies files (it never erases or formats), skips unchanged ones, stops if either partition isn't mounted, and replaces the launcher last. **It was tested against a simulated KEM on the PC but has never run on the real one.** Get the user's OK first.

1. In the repo: `tar czf kem_bundle.tar.gz bin kem_led/ledctl deploy splash emulator/infones/host/nes_kem.arm`
2. Over serial, run `ps`. Freeze the extra `-sh` with `kill -STOP <pid>` (not the shell you're using), kill `launch.sh`, then `killall menu` (or `buttons`), `killall ledctl` and `dmesg -n 1`.
3. Disconnect and run `python deploy/send_kem.py COM7 kem_bundle.tar.gz`. Wait for SUCCESS.
4. Reconnect and run `mkdir -p /tmp/kem && cd /tmp/kem && tar xzf /tmp/rootfs.sqsh && sh deploy/deploy.sh`.
5. Wait for `=== INSTALLED`, then power-cycle. Don't pull power before that.

### The older packaged image

`kem_color_deploy_twinkle.tar.gz` is kept as the packaged two-game build, including patched binaries. Two cautions:

- Its own `colordeploy/deploy.sh` runs `flash_eraseall /dev/mtd10` if the splash partition won't mount, which would also erase the menu, Lights Out and Simon. Check with `mount` that `/var/volatile/flash2` is mounted first.
- That script has never been run on the KEM; its contents were installed file by file. It also puts back the two-game launcher.
