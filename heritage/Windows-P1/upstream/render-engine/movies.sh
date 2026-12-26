#!/bin/bash
set -euo pipefail
export XDG_CACHE_HOME="$PWD/cache"
mkdir -p cache/chunks releases
hash=$(sha256sum art/source/*.png render-engine/{letter.js,wind.h,silk.h,scene.cpp,layout.js,layers.sh,movies.sh} | sha256sum | cut -c1-16)
stamp=$(sha256sum art/source/*.png render-engine/{letter.js,wind.h,silk.h,scene.cpp,layout.js,layers.sh} | sha256sum | cut -c1-16)
if [ ! -s cache/scene ] || [ "$(cat cache/stamp 2>/dev/null || true)" != "$stamp" ]; then
  bash render-engine/layers.sh
  echo "$stamp" > cache/stamp
fi
for mode in 1 0; do
 k=day; w=1920; h=1080; crf=12
 if ((mode==0));then k=empty;w=1280;h=720;crf=14;fi
 list=cache/chunks/"$k".list
 : > "$list"
 for n in 0 90 180 270 360;do
   segment="$hash-$k-$n.mp4"
   path=cache/chunks/$segment
   if [ ! -s "$path" ] || [ "$(ffprobe -v error -show_entries stream=nb_frames -of csv=p=0 "$path" || true)" != 90 ];then
     echo "$(date -u) $k $n"
     cache/scene "$mode" "$n" "$((n+90))" | ffmpeg -v error -y -f rawvideo -framerate 30 -pixel_format rgb24 -video_size 1672x941 -i - -filter_threads 1 -vf "scale=$w:$h:flags=lanczos:out_color_matrix=bt709:out_range=tv,setsar=1,format=yuv420p" -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -qp 0 -preset ultrafast -threads 2 -an -movflags faststart "$path.tmp.mp4"
     test "$(ffprobe -v error -show_entries stream=nb_frames -of csv=p=0 "$path.tmp.mp4")" = 90
     mv "$path.tmp.mp4" "$path"
   fi
   echo "file '$segment'" >> "$list"
   echo "$hash   $segment    verified 90" >> checkpoints/segments.log
 done
 ffmpeg -v error -y -f concat -safe 0 -i "$list" -map 0:v:0 -an -c:v libx264 -preset fast -qp "$crf" -threads 2 -x264-params "keyint=500:min-keyint=500:scenecut=0:ipratio=1:pbratio=1" -movflags +faststart releases/"$k".mp4
done
ffmpeg -v error -y -threads 2 -f concat -safe 0 -i cache/chunks/day.list -filter_threads 1 -vf 'scale=1280:720:flags=lanczos' -preset fast -threads 2 -c:v libx264 -qp 16 -x264-params "keyint=500:min-keyint=500:scenecut=0:ipratio=1:pbratio=1" -an -movflags +faststart releases/June-Promise-720p.mp4
mv releases/day.mp4 releases/June-Promise-1080p.mp4
cp releases/empty.mp4 mobile-preview/base.mp4
cp tests/sample0.png releases/Still.png
echo "$(date -u) complete"
