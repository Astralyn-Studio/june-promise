#!/bin/bash
set -euo pipefail
dir=${1:?pass the output directory}
mkdir -p "$dir"
font=/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
cap="drawtext=fontfile=$font:fontsize=29:fontcolor=white:box=1:boxcolor=0x163630@0.84:boxborderw=12:x=28:y=24"
base='2027.06.21   ·   上海 330°'
enc=(-an -c:v libx264 -pix_fmt yuv420p -threads 2 -preset veryfast -crf 16 -movflags +faststart)
render(){
 local width=$1 level=$2 mode=$3 frames=$4 vf=$5 name=$6
 build/proof "$mode" "$frames" 17.5 20270621 "$level" 330 |
   ffmpeg -nostdin -loglevel error -f rawvideo -pix_fmt bgra -s "${width}x$((width*9/16))" -r 30 -i - -vf "$vf" "${enc[@]}" -y "$dir/$name.mp4"
}
render 1920 0 -1 660 "$cap:text='$base     17时30分     晴 → 云 → 雨 → 放晴     模拟天气加速过渡'" weather
render 1920 0 -2 540 "$cap:text='$base     04时至22时     模拟晴天     时钟 ×3600'" daylight
render 3840 2 7 330 "crop=864:1260:0:90,$cap:text='06.21  上海 17时30分   330°   模拟雷雨阵风 · 原速'" glass
ffmpeg -nostdin -v error -i "$dir/weather.mp4" -i "$dir/daylight.mp4" -i "$dir/glass.mp4" -filter_complex '[0:v]scale=1024:576,setsar=1[a];[1:v]scale=1024:576,setsar=1[b];[2:v]scale=394:576,setsar=1,pad=1024:576:314:0:0x162f32[c];[a][b][c]concat=n=3:v=1:a=0' "${enc[@]}" -crf 23 -y "$dir/mobile.mp4"
for m in "$dir"/*.mp4;do
 ffprobe -v error -select_streams v:0 -show_entries stream=width,height,nb_frames,duration,r_frame_rate -of csv "$m"
done
