#!/bin/sh
# Custom KEM launcher: splash -> home(buttons) -> swarm on launch key.
. /opt/kem/kem.conf 2>/dev/null || true
: ${NCOLS:=14}; : ${KEYMAP:=}; : ${SWARM_KEY:=13}
: ${SPLASH_FRAMES:=40}; : ${SPLASH_MS:=50}
/opt/kem/fbsplash /opt/kem/splash "$SPLASH_FRAMES" "$SPLASH_MS"
while true; do
    /opt/kem/buttons "$NCOLS" "$KEYMAP" "$SWARM_KEY"
    [ $? -eq 42 ] && /opt/kem/swarm "$NCOLS" "$KEYMAP"
done
