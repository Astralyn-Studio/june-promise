#!/bin/bash
set -euo pipefail
dest=build/stills
mkdir -p "$dest"
shot(){
 local name=$1 mode=$2 hour=$3 date=${4:-20270621} level=${5:-0}
 local sizes=(1920x1080 2560x1440 3840x2160)
 build/proof "$mode" 1 "$hour" "$date" "$level" | ffmpeg -y -v error -f rawvideo -pix_fmt bgra -s "${sizes[$level]}" -i - -frames:v 1 -pix_fmt rgb24 "$dest/$name.png"
}
shot sunny 1 16
shot rain 4 16
shot fog 6 16
shot master 1 16 20270621 2
shot cloudy 2 16
shot grey 3 16
shot drizzle 8 16
shot clearing 10 16
shot snow 5 16 20270115
shot thunder 7 16
shot january 1 16 20270115
shot march 1 16 20270315
shot dawn 1 4.65
shot morning 1 8
shot noon 1 12
shot sunset 1 18.75
shot blue 1 19.25
shot night 1 23.5
shot qhd 1 16 20270621 1
shot rain4k 4 16 20270621 2
