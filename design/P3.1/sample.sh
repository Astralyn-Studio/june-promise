#!/usr/bin/env bash
set -euo pipefail
# from design/P3.1 with path to checked-out P2 as first argument
P2=$(realpath "$1")
out=$(pwd)/assets
scratch=$(mktemp -d)
g++ -I"$P2/src" -O2 -std=c++17 src/sample.cpp -o "$scratch/solar"
"$scratch/solar" > "$out/solar.js"
g++ -O3 -ffast-math -std=c++17 "$P2/src/proof.cpp" -lzstd -pthread -o "$scratch/proof"
mkdir -p "$scratch/build"
if test -f "$P2/build/solar.jpf"; then
  ln -s "$P2/build/solar.jpf" "$scratch/build/"
else
  ln -s "$P2/assets/prebuilt/solar.jpf" "$scratch/build/"
fi
cd "$scratch"
frame(){
  ./proof 20270621 "$2" 0 1 | ffmpeg -loglevel error -y -f rawvideo -video_size 1672x941 -pixel_format bgra -i - -frames:v 1 -pix_fmt yuv444p -q:v 1 "$out/$1.jpg"
}
frame day 9.6
frame eve 18.86666666667
frame night 21.3
