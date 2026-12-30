#!/bin/sh
# Install the current build on the KEM from an unpacked bundle (see docs/KEM_NOTES.md).
# Only copies files: it never formats or erases a partition. Unchanged files are skipped.
cd "$(dirname "$0")/.." || exit 1
B=/var/volatile/flash/kem/bin          # mtd9, nearly full
G=/var/volatile/flash2/kem/bin         # mtd10
N=/var/volatile/flash2                 # NES emulator and .nes files
SP=/var/volatile/flash2/kem/splash
fail() { echo "FAILED: $1 -- launcher not changed"; exit 1; }
for m in /var/volatile/flash /var/volatile/flash2; do
    mount | grep -q " $m " || fail "$m is not mounted"
done
# remove first: there is no room on mtd9 for two copies, and the old one may be running
put() {
    cmp -s "$1" "$2" && { echo "same     $2"; return; }
    rm -f "$2"; cp "$1" "$2" && chmod 755 "$2" && cmp "$1" "$2" || fail "$2"
    echo "updated  $2"
}
mkdir -p "$B" "$G" "$SP" || fail mkdir
put kem_led/ledctl      "$B/ledctl"
put bin/fbsplash.arm    "$B/fbsplash"
put bin/buttons.arm     "$B/buttons"   # original menu, used only if $G/menu is missing
put bin/swarm2_led.arm  "$B/swarm2_led"
put bin/doom.arm        "$B/doom"
put bin/menu.arm        "$G/menu"
put bin/lightsout.arm   "$G/lightsout.arm"
put bin/simon.arm       "$G/simon.arm"
put bin/frogger.arm     "$G/frogger.arm"
for f in hourglass matrix lavalamp batcolony; do put bin/$f.arm "$G/$f.arm"; done
put emulator/infones/host/nes_kem.arm "$N/nes_kem.arm"
for f in splash/*.rle; do put "$f" "$SP/${f##*/}"; done
# launcher last, so a failed copy above leaves the old one in place
L=/var/volatile/flash/kem/launch.sh
cp deploy/launch.sh $L.new && chmod 755 $L.new && cmp deploy/launch.sh $L.new && mv $L.new $L || fail launch.sh
sync
for r in mspacman.nes supermario.nes tetris.nes mariobros.nes; do [ -f "$N/$r" ] || echo "note: $N/$r is missing (not in the repo, supply your own)"; done
echo "=== INSTALLED. Power-cycle to see it. ==="
