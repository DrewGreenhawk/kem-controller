#!/bin/sh
# KEM color launcher: keep the stock app's 24bpp color scanout (no fbset reset)
. /opt/kem/kem.conf 2>/dev/null || true
: ${NCOLS:=14}; : ${SWARM_KEY:=14}; : ${DOOM_KEY:=13}
# Sidecar Hero lanes = the 14 side buttons in KEYMAP_ALL order (idx 0..13).
# fb0 gets lanes 0..6, fb1 gets 7..13. If a lane doesn't match its button,
# reorder these 14 codes and redeploy -- no rebuild needed.
KEYMAP_GAME="521,113,59,182,119,523,234,514,115,158,114,513,352,139"
B=/var/volatile/flash/kem/bin
WAD=/opt/kem/doom1.wad
[ -f /var/volatile/flash/kem/doom1.wad ] && WAD=/var/volatile/flash/kem/doom1.wad
/bin/ipphone >/dev/null 2>&1 &
sleep 5
killall ipphone 2>/dev/null
sleep 1
# button LEDs: all on (bi-color red+green pins) so every key is lit while powered
for n in 1 3 4 5 46 63 72 108 109 111 112 113 120 121 129 133 137 139; do
    [ -d /sys/class/gpio/gpio$n ] || echo $n > /sys/class/gpio/export 2>/dev/null
    echo out > /sys/class/gpio/gpio$n/direction 2>/dev/null
    echo 1   > /sys/class/gpio/gpio$n/value     2>/dev/null
done
# NOTE: deliberately NO fbset -- the 16bpp reset is what flattened color to gray
# mount the big config-fs2 partition (mtd10) that holds the splash frames
if ! mount | grep -q /var/volatile/flash2; then
    mkdir -p /var/volatile/flash2
    mount -t jffs2 /dev/mtdblock10 /var/volatile/flash2 2>/dev/null
fi
# full splash: bat phases in -> Jailbreak writes -> SUCCESS -> explosion
[ -d /var/volatile/flash2/kem/splash ] && "$B/fbsplash" /var/volatile/flash2/kem/splash 39 8
while true; do
    "$B/buttons" 16 "$KEYMAP_ALL" "$SWARM_KEY" "$DOOM_KEY"
    rc=$?
    [ $rc -eq 42 ] && "$B/swarm2" "$NCOLS" "$KEYMAP_GAME"
    [ $rc -eq 43 ] && ( cd /var/volatile 2>/dev/null; HOME=/var/volatile "$B/doom" -iwad "$WAD" )
done
