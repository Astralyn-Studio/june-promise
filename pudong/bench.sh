#!/bin/bash
set -eu
export DISPLAY="${P4_TEST_DISPLAY:?Test display required}"
: "${WINEPREFIX:?Test prefix required}"
Xvfb "$DISPLAY" -screen 0 3840x2160x24 -nolisten tcp -ac -noreset >build/xbench.log 2>&1 &
xp=$!
trap 'kill "$xp" || true' EXIT
sleep 1
exe=$PWD/portable/JunePromise.exe
mkdir -p build/run
for tuple in '1920x1080 1' '1920x1080 4' '2560x1440 4' '3840x2160 4' '1920x1080 5'; do
 set -- $tuple
 secs=6; opt=(); if [ "$1" = 3840x2160 ]; then secs=10;opt=(--fullscreen);fi
 (cd build/run && timeout 40 wine64 "$exe" --offline --size="$1" "${opt[@]}" --gdi --bench=$secs --weather="$2" --preview=20270621 --hour=16)
 cp build/run/metrics.csv "pudong/evidence/$1-$2.csv"
 tail -1 build/run/metrics.csv
done
