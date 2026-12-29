# KEM new games + splash sweep — drop-in for the twinkle build

Built and logic-tested in the cloud, then installed and confirmed on the KEM on 2026-12-27.
LEDs use the existing `ledctl`.

## Lights Out  (lightsout.arm)
- 2 cols x 7 rows = the 14 side buttons. Press flips self + up/down/across. Start
  scrambled, win = all green. Scramble = 14 random presses from solved -> always solvable.
- Run: `lightsout.arm 14 "521,113,59,182,119,523,234,514,115,158,114,513,352,139"`
- Two modes; it always starts in easy. The mode shows at the bottom edge of both screens.
  - **Easy:** red/green, scrambled with 14 random presses.
  - **Hard:** each press steps those buttons red -> amber -> green -> red, scrambled with 22
    random presses. Some buttons need pressing twice. All green still wins.
- Page-2 (516) quit, Page-1 (517) switch easy/hard and deal a new puzzle. Needs fb0/fb1 + event0.
- On a win all 16 buttons flash green for 3 s, then the 14 side buttons stay green.
- Test build one press from solved (easy mode only): add `-DSCRAMBLE=1`.
- Tested: `lotest.c` 12/12 (toggle, 20000 scrambles per mode all solvable, win, difficulty, 3-color cycle).

## Simon  (simon.arm)
- Watch a growing green sequence on the buttons, repeat it. Wrong press = game over,
  round count = score. Pads = the 14 side buttons.
- Run: `simon.arm 14 "521,113,59,182,119,523,234,514,115,158,114,513,352,139"`
- Page-2 (516) quit; after game over, any button starts a new game.
- Presses during WATCH and the red game-over lights are ignored; Page-2 quits at any time.
- Tested: `simontest.c` 5/5 (replay advances, wrong press ends, growth, range).

## LEDs
Both spawn `/var/volatile/flash/kem/bin/ledctl <btn> <color> ...` (ledctl resets+sets,
so a brief blink per update — fine, or add a no-reset path to ledctl later).

## Menu integration
The menu (`src/buttons.c`, on the KEM as `/var/volatile/flash2/kem/bin/menu`) exits with a code
that `deploy/launch.sh` maps to a game: 42 Sidecar Hero, 43 Doom, 44 Lights Out, 45 Simon,
46 Ms. Pac-Man, 47 Super Mario Bros. (NES, see `emulator/README.md`).
To add a game in row 7: give it a code in `action()`, add a `row()` in `render()`, and add a
line to `launch.sh`. Put the binary on flash2; the other partition is nearly full.

## Splash red sweep
Built into `deploy/launch.sh`: 7 steps of 0.6 s, matched to the 4.27 s splash. Change `SWEEP_STEP`
(microseconds) if the splash changes. `splash_sweep.snippet.sh` is the standalone version.
