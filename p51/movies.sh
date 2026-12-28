#!/usr/bin/env bash
set -euo pipefail
dest=${3:?output directory required}
mkdir -p "$dest"
font=/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
caption="drawtext=fontfile=$font:fontsize=30:fontcolor=white:box=1:boxcolor=0x122832@0.82:boxborderw=12:x=25:y=25"
encode=(-an -c:v libx264 -pix_fmt yuv420p -threads 3 -crf 17 -preset veryfast -movflags +faststart)
raw=(-f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate 30 -i -)
build/proof -1 720 17.5 20270621 0 330 "$1" "$2" |
 ffmpeg -v error -y "${raw[@]}" -vf "$caption:text='2027-06-21  17时30分  ·  上海 330°    模拟天气加速过渡  /  晴至大雨再转晴'" "${encode[@]}" "$dest/weather.mp4"
ffmpeg -v error -y -i "$dest/weather.mp4" -vf "crop=392:564:0:76,scale=672:966,$caption:text='06月21日 17时30分 · 模拟天气加速'" "${encode[@]}" "$dest/glass.mp4"
build/proof -4 300 14 20270621 0 330 "$1" "$2" |
 ffmpeg -v error -y "${raw[@]}" -vf "crop=1472:504:0:576,$caption:text='2027-06-21  上海 14至18时  ·  330°  模拟晴天  /  1440 倍速'" "${encode[@]}" "$dest/projection.mp4"
ffmpeg -v error -y -i "$dest/weather.mp4" -i "$dest/projection.mp4" -filter_complex '[0:v]scale=960:540,setsar=1[a];[1:v]scale=960:328,pad=960:540:0:106,setsar=1[b];[a][b]concat=n=2:v=1:a=0' "${encode[@]}" -crf 23 "$dest/mobile.mp4"
