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

## Frogger  (frogger.arm)
- Cross the road on the second screen, then ride logs over the river on the first. Fill all five
  home bays to win. Three lives; cars and water kill.
- Left-hand buttons: 2 up, 5 down, 3 left, 4 right. Right-hand: 11 up, 14 down, 12 left, 13 right.
- Page-2 (516) quit, Page-1 (517) restart after winning or losing.
- Run: `frogger.arm 14 "521,113,59,182,119,523,234,514,115,158,114,513,352,139"`
- Tested: `frogtest.c` 9/9.

## Hourglass timer  (hourglass.arm)
- One hour of sand, with the time left as MM:SS above the glass.
- Buttons 1-7 set the level: 1 = 60:00, 2 = 6/7 of an hour, ... 7 = 1/7 (8:35). Any other button exits.
- Buttons 1-7 start amber. Every 1/7 of an hour the top one goes out and falls to the lowest free
  button (14, then 13, ...).
- At 00:00 it stops and a pair of amber lights sweeps from 7+8 out to 1+14 and back, until a level
  is set or another button exits.
- It keeps running while you use the menu or play a game (end time in `/tmp/hourglass.end`, lost at
  power-off). Nothing interrupts a game when it runs out; the alarm shows when you open it again.
  With no timer running it opens at 60:00.
- Run: `hourglass.arm [KEYMAP_GAME] [SPEED]`. `hourglass.arm 60` is a demo: an hour in about a minute.

## Screensavers  (any button exits)
- **Matrix** (`matrix.arm`): falling code; 3-4 green button lights fall in step with the streams.
- **Lava Lamp** (`lavalamp.arm`): the lava fades red -> green -> blue -> red, 30 s per change. No
  button lights. `SAVER_FPS=1` prints the frame rate.
- **Bat Colony** (`batcolony.arm`): bats fly in and roost; the button beside a roosting bat is red.
- Matrix, Bat Colony and the hourglass share `src/saver.h`, which drives the LEDs through
  `kem_led/kem_led.c`.
- Build (Zig, from the repo root):
  `zig cc -target arm-linux-musleabi -mcpu=arm926ej_s -O2 -std=gnu99 -static -s -o bin/matrix.arm src/matrix.c kem_led/kem_led.c -lm`

## LEDs
Lights Out and Simon spawn `/var/volatile/flash/kem/bin/ledctl <btn> <color> ...` (ledctl resets+sets,
so a brief blink per update). To avoid the blink, link `kem_led/kem_led.c` as the screensavers do.

## Menu integration
The menu (`src/buttons.c`, on the KEM as `/var/volatile/flash2/kem/bin/menu`) exits with a code
that `deploy/launch.sh` maps to a game: 42 Sidecar Hero, 43 Doom, 44 Lights Out, 45 Simon,
46 Ms. Pac-Man, 47 Super Mario Bros., 48 Tetris, 49 Mario Bros. (NES, see `emulator/README.md`),
50 Frogger, 51 Hourglass, 52 Matrix, 53 Lava Lamp, 54 Bat Colony.
Each side button is one slot; 10-12 are free. To add a game, fill a slot in `items[0]` in
`src/buttons.c` with a new code, name and colors, update the expected codes in its `HOST_BUILD` test,
and add a line to `launch.sh` and `deploy.sh`. Screensavers go in `items[1]`, the second page.
Put the binary on flash2; the other partition is nearly full.

## Splash red sweep
Built into `deploy/launch.sh`: 7 steps of 0.6 s, matched to the 4.27 s splash. Change `SWEEP_STEP`
(microseconds) if the splash changes. `splash_sweep.snippet.sh` is the standalone version.
