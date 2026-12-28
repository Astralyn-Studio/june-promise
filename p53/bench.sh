#!/bin/bash
# Run from a binary directory on a 3840x2160 desktop. Common WGS84 reference,
# 330 degree bearing, zero horizon, open sash and default wind/lighting.
set -euo pipefail
wineserver64 -p240 || true
run(){
 local width=$1 mode=$2 label=$3
 shift 3
 local args=(--size="${width}x$((width*9/16))" --offline --bench=5 --trace --preview=20270621 --hour=17.5 --weather="$mode")
 if [[ $width = 3840 ]];then args+=(--fullscreen);fi
 timeout 55 wine64 JunePromise.exe "${args[@]}" "$@"
 mv metrics.csv "$width-$mode-$label.csv"
 mv frames.csv "$width-$mode-$label.frames"
 tail -1 "$width-$mode-$label.csv"
}
for w in 3840 1920 2560; do
 for mode in 1 4 5 7;do run "$w" "$mode" cap --gdi;done
done
run 3840 1 repeat2 --gdi
run 3840 1 repeat3 --gdi
run 3840 1 free --gdi --uncapped
run 1920 1 free --gdi --uncapped
