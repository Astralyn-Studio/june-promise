#!/bin/bash
# Dedicated Wine prefix and unused display only.
set -eu
: "${P4_TEST_DISPLAY:?Use an isolated test display}" "${WINEPREFIX:?Set a dedicated prefix}"
export DISPLAY="$P4_TEST_DISPLAY"
Xvfb "$DISPLAY" -screen 0 1440x810x24 -nolisten tcp -ac -noreset >build/xvfb.log 2>&1 &
xpid=$!
trap 'kill "$xpid" || true' EXIT
sleep 1
wine64 portable/JunePromise.exe --gdi --fullscreen --preview=20270621 --hour=16 --weather=1 >build/wine.log 2>&1 &
pid=$!
for n in {1..175}; do
 id=$(xdotool search --onlyvisible --name '六月之约'|head -1 || true)
 if [ -n "$id" ];then break;fi
 sleep .15
done
test -n "$id"
xdotool windowfocus "$id";sleep 1
shot(){ xdotool mousemove 44 702; sleep .55; import -silent -window root -quality 93 "pudong/screens/$1.jpg";kill -0 "$pid"; }
click(){ xdotool mousemove "$1" "$2";xdotool click 1;sleep .5; }
shot windows
xdotool key w; sleep .4; shot panel
click 792 518
click 840 477
click 1150 475
sleep 4; shot trial
xdotool key Escape; sleep 1; xdotool key w; sleep .4;click 1150 475
click 1140 692
xdotool key Escape
sleep 5
shot rain
xdotool key r; sleep .5;xdotool key t;shot solar
xdotool key Escape; sleep .5;xdotool key q
wait "$pid"
