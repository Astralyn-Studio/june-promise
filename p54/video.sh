#!/bin/bash
set -euo pipefail
dir=${1:-build/p54/video}
mkdir -p "$dir"
g++ -O3 -pthread -std=c++17 p54/film.cpp -lzstd -o build/film
font=/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
txt="drawtext=fontfile=$font:fontcolor=white"
subtitle="上海  2027.06.21   ·   330°   /   模拟天气   ·   示例板书"
mov="17 时 30 分   晴转雨再放晴    /    天气响应 ×30"
night="17 时 30 分至 20 时   晴    /    时间 ×1125"
hold="20 时   晴    /    正常速度"
label="$txt:fontsize=28:x=44:y=1013:box=1:boxcolor=0x142633@0.78:boxborderw=13"
echo frame,hour,input,cloud,rain,wet,drops,merges,direct > "$dir/sequence.csv"
build/film 2>>"$dir/sequence.csv" | ffmpeg -loglevel error -y -f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate 30 -i - -an -vf "format=yuv420p" -c:v libx264 -crf 14 -threads 4 -preset veryfast build/clean54.mp4
ffmpeg -loglevel error -y -i build/clean54.mp4 -vf "$label:text='$subtitle    ·    $mov':enable='lt(t,20)', $label:text='$subtitle    ·    $night':enable='between(n,600,839)', $label:text='$subtitle    ·    $hold':enable='gte(n,840)'" -c:v libx264 -preset veryfast -crf 17 -threads 4 -movflags +faststart "$dir/JunePromise-HD.mp4"
m="$txt:fontsize=25:x=(w-tw)/2:y=1215"
ffmpeg -loglevel error -y -i build/clean54.mp4 -filter_complex "[0:v]split[a][b];[a]crop=416:624:0:8,scale=720:746:force_original_aspect_ratio=increase,crop=720:746[win];[b]scale=720:404[room];[win][room]vstack=inputs=2,pad=720:1280:0:58:color=0x152b33,setsar=1,$txt:fontsize=28:text='六月之约     /     极致画境     ·     上海   2027.06.21':x=(w-tw)/2:y=11,$m:text='$mov':enable='lt(n,600)',$m:text='$night':enable='between(n,600,839)',$m:text='$hold':enable='gte(n,840)',$txt:fontsize=20:text='模拟天气  ·  330°  ·  示例板书':x=(w-tw)/2:y=1250,fps=24" -r 24 -c:v libx264 -pix_fmt yuv420p -preset veryfast -crf 23 -threads 4 -movflags +faststart "$dir/JunePromise-mobile.mp4"
