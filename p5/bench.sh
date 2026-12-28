#!/bin/bash
# Use only a private 3840x2160 Xvfb display and dedicated Wine prefix.
set -euo pipefail
: "${WINEPREFIX:?Choose an isolated test prefix}"
export DISPLAY="${P5_TEST_DISPLAY:?Choose a dedicated X display}"
mkdir -p build/wine
exe="$PWD/portable/JunePromise.exe"
cd build/wine
sample(){
 local mode=$1 size=$2 seconds=$3 name=$4
 local args=()
 if [[ $size = 3840x2160 ]]; then args+=(--fullscreen); fi
 timeout "$((seconds+45))" wine64 "$exe" --offline --size="$size" "${args[@]}" --gdi --bench="$seconds" --weather="$mode" --preview=20270621 --hour=16 &
 local process=$!
 sleep 4
 import -window root -quality 95 "$name.jpg"
 wait "$process"
 mv metrics.csv "$name.csv"
 tail -1 "$name.csv"
}
if [[ ${1:-} = stress ]]; then
 sample 7 1920x1080 60 storm
 sample 5 1920x1080 60 snow
else
 sample 1 1920x1080 6 1920x1080-1
 sample 4 1920x1080 6 1920x1080-4
 sample 4 2560x1440 6 2560x1440-4
 sample 4 3840x2160 10 3840x2160-4
 sample 5 1920x1080 6 1920x1080-5
fi
