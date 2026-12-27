#!/bin/bash
# Test switching from offline mode to an actual HTTPS request. Use a dedicated
# prefix only. The script enables synchronization for the public default point.
set -eu
: "${WINEPREFIX:?Provide a fresh test prefix}" "${P4_TEST_DISPLAY:?Use an isolated display}"
export DISPLAY=$P4_TEST_DISPLAY
Xvfb "$DISPLAY" -screen 0 1440x810x24 -nolisten tcp -ac -noreset >build/resume.log 2>&1 &
xp=$!
trap 'kill "$xp" || true' EXIT
sleep 1
wine64 portable/JunePromise.exe --offline --gdi --fullscreen >build/net-test.log 2>&1 &
pid=$!
for i in {1..175};do
 id=$(xdotool search --onlyvisible --name '六月之约'|head -1 || true)
 if [ -n "$id" ];then break;fi
 sleep .15
done
test -n "$id"
xdotool windowfocus "$id";xdotool key w;sleep 1
capture(){ xdotool mousemove 46 735;sleep .45;import -silent -window root -quality 93 "pudong/screens/$1.jpg"; }
capture offline
xdotool mousemove 521 596;xdotool click 1
sleep 6;capture resumed
xdotool key Escape;sleep .5;xdotool key q;wait "$pid"
