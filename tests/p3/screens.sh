#!/bin/bash
# Run on an unused display with the project's Wine test prefix.
set -euo pipefail
export DISPLAY=${P3_DISPLAY:-:136}
wineserver64 -w
Xvfb "$DISPLAY" -screen 0 3840x2160x24 -nolisten tcp -ac -noreset >build/4k-x.log 2>&1 &
server=$!
trap 'kill "$server"' EXIT
sleep .5
out=$PWD/tests/p3/screens;mkdir -p "$out" tests/p3/bench/full-4k
start(){
 wine64 "$1" --fullscreen --gdi --preview=20270621 --hour=18.8666667 "${@:2}" > "$out/../../.."/build/4k.log 2>&1 &
 pid=$!
 for i in $(seq 1 200);do id=$(xdotool search --onlyvisible --name '六月之约'|head -1||true);[ -z "$id" ]||break;sleep .1;done
 test -n "$id";xdotool windowfocus "$id";sleep .6
}
key(){ xdotool key "$1";sleep .45; }
move(){ xdotool mousemove $(( $1*8/3 )) $(( $2*8/3 )); }
click(){ move "$1" "$2"; xdotool click 1;sleep .45; }
shot(){
 move 1340 650;sleep .55;kill -0 "$pid"
 import -silent -window root -quality 97 "$out/$1.jpg"
}
enter(){ xdotool type --delay 55 "$1"; key Return; }
bench(){
 local exe=$PWD/portable/JunePromise.exe
 cd tests/p3/bench/full-4k
 start "$exe" --bench=10
 key t;wait "$pid"
 cat metrics.csv
 cd ../../../../
}
bench
start portable/JunePromise.exe
shot wall
key t;shot dusk
click 1125 373;enter 0936;shot day
click 1125 373;enter 2118;shot night
click 1125 373;enter 1852
click 742 293;shot calendar;key Escape
key F7;shot astro
key s;shot board
click 748 121;shot room
click 834 121;shot display
click 937 121;shot general
click 1025 121;shot about
key Escape;move 1070 175;xdotool click 3; sleep .6
move 1183 322;sleep .4
import -window root -quality 97 -silent "$out/menu.jpg"
key Escape;key alt+F4;wait "$pid"
if [ -n "${P2_EXE:-}" ]; then
 start "$P2_EXE";key t;shot P2-light;key Escape;key s;shot P2-board;key Escape;key alt+F4;wait "$pid"
fi
identify -format '%f %wx%h\n' "$out"/*.jpg

