#!/bin/sh
# KEM color launcher: keep the stock app's 24bpp color scanout (no fbset reset)
. /opt/kem/kem.conf 2>/dev/null || true
: ${NCOLS:=14}; : ${SWARM_KEY:=14}; : ${DOOM_KEY:=13}
# Sidecar Hero lanes = the 14 side buttons in KEYMAP_ALL order (idx 0..13).
# fb0 gets lanes 0..6, fb1 gets 7..13. If a lane doesn't match its button,
# reorder these 14 codes and redeploy -- no rebuild needed.
KEYMAP_GAME="521,113,59,182,119,523,234,514,115,158,114,513,352,139"
B=/var/volatile/flash/kem/bin
# menu, Lights Out and Simon live on the bigger partition (mtd10); $B is nearly full
G=/var/volatile/flash2/kem/bin
# NES emulator and its .nes files (not in the repo: supply your own)
N=/var/volatile/flash2
WAD=/opt/kem/doom1.wad
[ -f /var/volatile/flash/kem/doom1.wad ] && WAD=/var/volatile/flash/kem/doom1.wad
/bin/ipphone >/dev/null 2>&1 &
sleep 5
killall ipphone 2>/dev/null
sleep 1
# NOTE: deliberately NO fbset -- the 16bpp reset is what flattened color to gray
# mount the big config-fs2 partition (mtd10) that holds the splash frames
if ! mount | grep -q /var/volatile/flash2; then
    mkdir -p /var/volatile/flash2
    mount -t jffs2 /dev/mtdblock10 /var/volatile/flash2 2>/dev/null
fi
# full splash: bat phases in -> Jailbreak writes -> SUCCESS -> explosion
# with a red LED sweep closing in from the ends (1+14 ... 7+8), timed to the splash
SWEEP_STEP=600000   # microseconds; 7 steps = 4.2 s, splash = 4.27 s from a cold boot
                    # (usleep because the KEM's sleep rejects fractions)
[ -d /var/volatile/flash2/kem/splash ] && {
    (
        L=""
        for pr in "1 14" "2 13" "3 12" "4 11" "5 10" "6 9" "7 8"; do
            set -- $pr
            L="$L $1 red $2 red"
            "$B/ledctl" $L
            usleep $SWEEP_STEP
        done
    ) >/dev/null 2>&1 &
    SWEEPPID=$!
    "$B/fbsplash" /var/volatile/flash2/kem/splash 39 8
    # only one program may drive the LEDs: let the sweep finish before twinkle
    wait $SWEEPPID 2>/dev/null
}
# six-game menu; fall back to the original two-game one if it isn't installed
MENU="$G/menu"; [ -x "$MENU" ] || MENU="$B/buttons"
while true; do
    # twinkle the button LEDs while the menu is up; they go dark when it exits
    "$B/ledctl" twinkle >/dev/null 2>&1 &
    LEDPID=$!
    "$MENU" 16 "$KEYMAP_ALL" "$SWARM_KEY" "$DOOM_KEY"
    rc=$?
    kill $LEDPID 2>/dev/null; wait $LEDPID 2>/dev/null
    # swarm2_led = swarm2 patched to report each mispress; ledctl lights the buttons
    [ $rc -eq 42 ] && "$B/swarm2_led" "$NCOLS" "$KEYMAP_GAME" | "$B/ledctl" swarm "$KEYMAP_GAME"
    # Doom: green = move, red = fire, amber = use (12), weapon (4), menu (1), yes (11)
    [ $rc -eq 43 ] && {
        "$B/ledctl" 14 green 13 green 7 green 6 green 9 green 8 green 5 red 12 amber 4 amber 1 amber 11 amber
        ( cd /var/volatile 2>/dev/null; HOME=/var/volatile "$B/doom" -iwad "$WAD" )
    }
    [ $rc -eq 44 ] && "$G/lightsout.arm" 14 "$KEYMAP_GAME"
    [ $rc -eq 45 ] && "$G/simon.arm" 14 "$KEYMAP_GAME"
    [ $rc -eq 46 ] && "$N/nes_kem.arm" "$N/mspacman.nes" "$KEYMAP_GAME"
    [ $rc -eq 47 ] && "$N/nes_kem.arm" "$N/supermario.nes" "$KEYMAP_GAME"
    [ $rc -eq 48 ] && "$N/nes_kem.arm" "$N/tetris.nes" "$KEYMAP_GAME"
    [ $rc -eq 49 ] && "$N/nes_kem.arm" "$N/mariobros.nes" "$KEYMAP_GAME"
    [ $rc -eq 50 ] && "$G/frogger.arm" 14 "$KEYMAP_GAME"
    # hourglass: buttons 1-7 set the level, any other exits; screensavers: any exits
    [ $rc -eq 51 ] && "$G/hourglass.arm" "$KEYMAP_GAME"
    [ $rc -eq 52 ] && "$G/matrix.arm"
    [ $rc -eq 53 ] && "$G/lavalamp.arm"
    [ $rc -eq 54 ] && "$G/batcolony.arm"
done
