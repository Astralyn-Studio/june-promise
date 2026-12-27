#!/bin/bash
set -eu -o pipefail
mkdir -p build/media
render(){
 build/proof "$1" "$2" 16 | ffmpeg -y -v error -f rawvideo -pix_fmt bgra -s 1672x941 -r 30 -i - -vf 'crop=1672:940:0:0,format=yuv420p' -an -c:v libx264 -preset veryfast -threads 2 -crf 16 -movflags +faststart "build/media/$3.mp4"
}
render -1 600 weather
render -2 450 sun
ffmpeg -loglevel error -y -i build/media/weather.mp4 -vf crop=352:564:0:0,scale=528:846 -c:v libx264 -preset veryfast -crf 15 -movflags +faststart build/media/window.mp4
ffmpeg -loglevel error -y -i build/media/weather.mp4 -i build/media/sun.mp4 -filter_complex '[0:v][1:v]concat=n=2:v=1:a=0,scale=854:480' -c:v libx264 -preset veryfast -crf 23 -movflags +faststart build/media/mobile.mp4
