#!/bin/bash
set -eu -o pipefail
mkdir -p pudong/screens
capture(){
 build/proof "$@" | ffmpeg -y -loglevel error -f rawvideo -pixel_format bgra -video_size 1920x1080 -framerate 30 -i - -frames:v 1 -q:v 2 "pudong/screens/$1.jpg"
}
for mode in 1 2 3 4 5 6 7 8 9 -3; do capture "$mode" 1 16;done
build/proof 1 1 18.5 | ffmpeg -y -loglevel error -f rawvideo -pixel_format bgra -video_size 1920x1080 -i - -frames:v 1 -q:v 2 pudong/screens/dusk.jpg
build/proof 4 1 21 | ffmpeg -y -loglevel error -f rawvideo -pixel_format bgra -video_size 1920x1080 -i - -frames:v 1 -q:v 2 pudong/screens/late.jpg
