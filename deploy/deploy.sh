#!/bin/sh
cd "$(dirname "$0")" || exit 1
mkdir -p /var/volatile/flash/kem/bin
cp fbsplash buttons swarm2 swarm2_led doom /var/volatile/flash/kem/bin/ || { echo "BIN copy FAILED"; exit 1; }
# ledctl may be running (menu twinkle), so swap it in instead of overwriting it
cp ledctl /var/volatile/flash/kem/bin/ledctl.new && mv /var/volatile/flash/kem/bin/ledctl.new /var/volatile/flash/kem/bin/ledctl || { echo "LEDCTL copy FAILED"; exit 1; }
chmod +x /var/volatile/flash/kem/bin/*
# remove dead weight: the OLD falling-dot game, replaced by swarm2 and no longer launched
rm -f /var/volatile/flash/kem/bin/swarm && echo "removed old swarm binary (freed space)"
cp launch.sh /var/volatile/flash/kem/launch.sh || { echo "launch copy FAILED"; exit 1; }
chmod +x /var/volatile/flash/kem/launch.sh
# splash lives on the big config-fs2 partition (mtd10), mounted at /var/volatile/flash2
mkdir -p /var/volatile/flash2
if ! mount | grep -q /var/volatile/flash2; then
    mount -t jffs2 /dev/mtdblock10 /var/volatile/flash2 2>/dev/null || {
        echo "formatting config-fs2 (mtd10)..."; flash_eraseall /dev/mtd10 2>/dev/null
        mount -t jffs2 /dev/mtdblock10 /var/volatile/flash2
    }
fi
SP=/var/volatile/flash2/kem/splash
rm -rf "$SP"; mkdir -p "$SP"
if cp splash/*.rle "$SP"/ 2>/dev/null && [ "$(ls "$SP"/*.rle 2>/dev/null|wc -l)" = "$(ls splash/*.rle|wc -l)" ]; then
    echo "splash: installed on mtd10 ($(du -sk "$SP"|awk '{print $1}')K, $(ls "$SP"/*.rle|wc -l) frames)"
else
    echo "splash: copy FAILED"; rm -rf "$SP"
fi
rm -rf /var/volatile/flash/kem/splash   # free the small partition of any old splash
sync
echo "=== INSTALLED (color UI + Doom + rhythm Swarm). Power-cycle to see it. ==="
