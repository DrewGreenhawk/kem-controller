#!/bin/sh
# ---- writable override: future updates drop into mtdblock9 (no reflash) ----
[ -x /var/volatile/flash/kem/launch.sh ] && exec /var/volatile/flash/kem/launch.sh
. /opt/kem/kem.conf 2>/dev/null || true
: ${NCOLS:=14}; : ${SWARM_KEY:=14}; : ${DOOM_KEY:=13}; : ${SPLASH_FRAMES:=40}; : ${SPLASH_MS:=50}
# ---- bring the LCD up the proven way: let stock app init it, then take over ----
/bin/ipphone >/dev/null 2>&1 &
sleep 4
killall ipphone 2>/dev/null
sleep 1
fbset -fb /dev/fb0 -g 480 480 480 480 16 2>/dev/null
fbset -fb /dev/fb1 -g 480 480 480 480 16 2>/dev/null
# ---- binaries: prefer writable copy if present, else baked ----
BIN=/opt/kem
[ -d /var/volatile/flash/kem/bin ] && BIN=/var/volatile/flash/kem/bin
WAD=/opt/kem/doom1.wad
[ -f /var/volatile/flash/kem/doom1.wad ] && WAD=/var/volatile/flash/kem/doom1.wad
"$BIN/fbsplash" /opt/kem/splash "$SPLASH_FRAMES" "$SPLASH_MS"
while true; do
    "$BIN/buttons" 16 "$KEYMAP_ALL" "$SWARM_KEY" "$DOOM_KEY"
    rc=$?
    [ $rc -eq 42 ] && "$BIN/swarm" "$NCOLS" "$KEYMAP_GAME"
    [ $rc -eq 43 ] && ( cd /var/volatile 2>/dev/null; HOME=/var/volatile "$BIN/doom" -iwad "$WAD" )
done
