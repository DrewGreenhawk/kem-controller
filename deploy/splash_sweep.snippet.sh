# ---- Splash red sweep -> inward, then hand off to twinkle ----
# Already built into launch.sh; kept as a standalone reference.
# Add this in launch.sh RIGHT BEFORE the fbsplash line, as a background job.
# It lights buttons from the outer ends inward in red (1&14, 2&13, ... 7&8),
# reaching the center ~as the splash ends. Tune the sleep so 7 steps ~= splash length.
(
  L=""
  for pr in "1 14" "2 13" "3 12" "4 11" "5 10" "6 9" "7 8"; do
    set -- $pr
    L="$L $1 red $2 red"
    /var/volatile/flash/kem/bin/ledctl $L
    usleep 600000   # the KEM's sleep rejects fractions
  done
) &
# ... then the existing:  "$B/fbsplash" /var/volatile/flash2/kem/splash 39 8
# ... then start twinkle as the current build already does (all-red will hold until it does).
