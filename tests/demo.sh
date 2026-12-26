set -euo pipefail
mkdir -p build preview checkpoints
g++ -O3 -ffast-math -std=c++17 src/proof.cpp -lzstd -o build/demo
for d in 20270101 20270621; do
 build/demo $d 0 24 900 2>checkpoints/$d.csv | ffmpeg -nostdin -v error -y -f rawvideo -framerate 30 -video_size 1672x941 -pixel_format bgra -i - -filter_threads 1 -vf "scale=1920:1080:flags=lanczos:out_color_matrix=bt709:out_range=tv,setsar=1,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -crf 14 -preset veryfast -threads 2 -an -movflags +faststart build/$d.tmp.mp4
 mv build/$d.tmp.mp4 preview/$d.mp4
done
