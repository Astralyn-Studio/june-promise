#!/bin/bash
# Run only in an isolated Wine test prefix. Optional arguments select other virtual displays.
set -euo pipefail
export DISPLAY=${P3_DISPLAY:-:133}
work=$PWD
out=$PWD/tests/p3/bench
mkdir -p "$out" build
wineserver64 -w
Xvfb "$DISPLAY" -screen 0 3840x2160x24 -nolisten tcp -noreset -ac >build/bench-screen.log 2>&1 &
server=$!
trap 'kill "$server"' EXIT
sleep .5
wineserver64 -p8
measure(){
 local name=$1 size=$2 ui=$3; shift 3
 local dest="$out/$name"
 mkdir -p "$dest"
 cd "$dest"
 wine64 "$work/portable/JunePromise.exe" --size="$size" --preview=20270621 --hour=18.86667 --bench=7 "$@" >"$work/build/$name.log" 2>&1 &
 local pid=$!
 local id=""
 for j in $(seq 1 220);do id=$(xdotool search --onlyvisible --name '六月之约'|head -1||true);test -z "$id"||break;sleep .1;done
 test -n "$id"
 xdotool windowfocus "$id"
 if [ "$ui" == yes ];then xdotool key t; fi
 sleep 1
 if [ "$ui" == yes ];then
   import -window "$id" -silent -quality 96 "$work/build/$name.jpg"
 fi
 wait "$pid"
 echo "$name";tail -1 metrics.csv
 cd "$work"
}
for s in 1280x720 1920x1080 2560x1440 3840x2160;do
 measure "panel-$s" "$s" yes --gdi
done
measure scene-1080 1920x1080 no --gdi
measure scene-4k 3840x2160 no --gdi --fullscreen
measure scene-gl 1920x1080 no
measure panel-gl 1920x1080 yes
wineserver64 -w

