#!/bin/bash
# Full-speed desktop capture of the real executable. Use only a clean Wine test prefix.
set -euo pipefail
export DISPLAY=${P3_DISPLAY:-:132}
test "${P3_FIXTURE:-}" = 1
conf="$WINEPREFIX/drive_c/users/$USER/AppData/Local/JunePromise-Windbell/settings.ini"
test ! -e "$conf" && test ! -e "$conf.bak"
out=${P3_OUT:-$PWD/build}
wineserver64 -w
Xvfb "$DISPLAY" -screen 0 1920x1080x24 -nolisten tcp -noreset -ac >build/record-x.log 2>&1 &
server=$!
trap 'kill "$server"' EXIT
sleep .6
wine64 portable/JunePromise.exe --fullscreen --gdi --preview=20270621 --hour=9.6 >build/demo.log 2>&1 &
pid=$!
for j in $(seq 1 250);do id=$(xdotool search --onlyvisible --name '六月之约' |head -1||true);[ -z "$id" ]||break;sleep .1;done
test -n "$id"
xdotool windowfocus "$id" mousemove 1730 880
sleep .8
xwininfo -id "$id" |grep '1920x1080'
ffmpeg -hide_banner -loglevel warning -nostdin -y -f x11grab -video_size 1920x1080 -framerate 30 -draw_mouse 1 -thread_queue_size 20 -i "$DISPLAY" -an -c:v libx264 -preset ultrafast -threads 2 -crf 15 -pix_fmt yuv420p -movflags +faststart "$out/Walkthrough.mp4" >build/capture.log 2>&1 &
rec=$!
sleep .45
python3 tests/p3/demo.py |tee tests/p3/timeline.txt
kill -INT "$rec"
wait "$rec" || test $? = 255
kill -0 "$pid"
xdotool key alt+F4
wait "$pid"
if [ -f "$conf" ];then mv "$conf" build/record-only.ini;fi
if [ -f "$conf.bak" ];then mv "$conf.bak" build/record-only.bak;fi
ffprobe -v error -select_streams v:0 -show_entries stream=codec_name,width,height,avg_frame_rate,duration,nb_frames -of default=nw=1 "$out/Walkthrough.mp4"
