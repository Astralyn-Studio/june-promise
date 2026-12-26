set -eu
python3 tests/compare.py
ffmpeg -nostdin -v error -y -threads 1 -i preview/20270101.mp4 -threads 1 -i preview/20270621.mp4 -filter_complex_threads 1 -filter_complex '[0:v]scale=960:540:flags=lanczos,pad=960:620:0:80:color=0x172d42[a];[1:v]scale=960:540:flags=lanczos,pad=960:620:0:80:color=0x14363c[b];[a][b]vstack,ass=build/compare.ass[v]' -map '[v]' -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -crf 15 -preset veryfast -threads 2 -an -movflags +faststart build/Compare.mp4
mv build/Compare.mp4 preview/Compare.mp4
