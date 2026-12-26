#!/bin/bash
set -euo pipefail
export XDG_CACHE_HOME="$PWD/cache"
font=/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc
ffmpeg -loglevel error -y -threads 2 -i prior/June-Promise-1080p.mp4 -threads 2 -i releases/June-Promise-1080p.mp4 -filter_complex_threads 1 -filter_complex "
[0:v]split=2[aw][ab];[1:v]split=2[bw][bb];
[aw]crop=496:692:0:0,pad=504:692:0:0:color=0xf6f3eb[l];
[bw]crop=496:692:0:0[r];
[l][r]hstack=shortest=1,pad=1000:760:0:60:color=0xf6f3eb,drawtext=fontfile=$font:text='A    /    原版':fontsize=26:fontcolor=0x3b5359:x=20:y=17,drawtext=fontfile=$font:text='A.1    /    精修':fontsize=26:fontcolor=0x285e57:x=524:y=17[t];
[ab]crop=1000:308:506:272,pad=1000:316:0:0:color=0xf6f3eb,drawtext=fontfile=$font:text='A':fontsize=24:fontcolor=0xe1eae9:x=20:y=24[a];
[bb]crop=1000:308:506:272,drawtext=fontfile=$font:text='A.1':fontsize=24:fontcolor=0xe1eae9:x=20:y=24[b];
[t][a][b]vstack=inputs=3:shortest=1[v]" -map '[v]' -an -frames:v 360 -c:v libx264 -preset fast -threads 2 -crf 15 -movflags +faststart releases/Compare.mp4
ffmpeg -loglevel error -y -ss 4.76667 -i releases/Compare.mp4 -frames:v 1 -q:v 1 releases/Compare.jpg
