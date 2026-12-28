#!/bin/bash
set -euo pipefail
dir=build/media
mkdir -p "$dir"
movie(){
 build/proof "$1" "$2" 16 20270621 0 |
 ffmpeg -v error -y -f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate 30 -i - -vf "$4,format=yuv420p" -an -c:v libx264 -threads 3 -preset veryfast -crf 16 -movflags +faststart "$dir/$3.mp4"
}
movie -1 720 weather null
movie -2 540 solar null
movie -4 300 shadows 'crop=1100:416:100:664'
ffmpeg -v error -y -i "$dir/weather.mp4" -vf 'crop=406:650:0:0,scale=624:1000' -c:v libx264 -preset fast -crf 15 -movflags +faststart "$dir/window.mp4"
ffmpeg -v error -y -i "$dir/weather.mp4" -i "$dir/solar.mp4" -filter_complex '[0:v][1:v]concat=n=2:v=1:a=0,scale=854:480' -c:v libx264 -preset veryfast -crf 23 -movflags +faststart "$dir/mobile.mp4"
