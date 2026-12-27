# KEM new games + splash sweep — drop-in for the twinkle build

Built and logic-tested in the cloud (no hardware access here). Deploy to the current
twinkle build, test on-device, then wire the menu keys. LEDs use the existing `ledctl`.

## Lights Out  (lightsout.arm)
- 2 cols x 7 rows = the 14 side buttons. Press flips self + up/down/across. Start
  scrambled, win = all green. Scramble = 14 random presses from solved -> always solvable.
- Run: `lightsout.arm 14 "521,113,59,182,119,523,234,514,115,158,114,513,352,139"`
- Page-2 (516) quit, Page-1 (517) new puzzle. Needs fb0/fb1 + event0.
- Tested: `lotest.c` 8/8 (toggle, 20000 scrambles all solvable, win, difficulty).

## Simon  (simon.arm)
- Watch a growing green sequence on the buttons, repeat it. Wrong press = game over,
  round count = score. Pads = the 14 side buttons.
- Run: `simon.arm 14 "521,113,59,182,119,523,234,514,115,158,114,513,352,139"`
- Page-2 (516) quit; after game over, any button starts a new game.
- Tested: `simontest.c` 5/5 (replay advances, wrong press ends, growth, range).

## LEDs
Both spawn `/var/volatile/flash/kem/bin/ledctl <btn> <color> ...` (ledctl resets+sets,
so a brief blink per update — fine, or add a no-reset path to ledctl later).

## Menu integration
`buttons` returns 42 (Swarm, key1) / 43 (Doom, key2). Add keys returning 44/45 and in launch.sh:
`[ $rc -eq 44 ] && "$B/lightsout" 14 "$KEYMAP_GAME"`
`[ $rc -eq 45 ] && "$B/simon"     14 "$KEYMAP_GAME"`
(For a quick test, run either .arm directly over serial.)

## Splash red sweep
`splash_sweep.snippet.sh` — add before the fbsplash line in launch.sh (background job),
tune the per-step sleep so 7 steps ~= splash length, then twinkle as now.

## NOT hardware-tested here
Logic + on-screen layout verified in the cloud. Real LEDs, buttons, timing, and the
launcher wiring need an on-device pass (Claude Code).
