#!/bin/bash
set -euo pipefail
measure(){
 local v=$1 w=$2 m=$3 rnd=$4 renderer=$5 h=$6
 shift 6
 local name="../perf/$rnd-$w-$m-$renderer-$v"
 if [[ $w == 3840 ]];then set -- "$@" --fullscreen;fi
 (
 cd "$v"
 timeout 180 wine64 JunePromise.exe --offline --size="${w}x$((w*9/16))" --preview=20270621 --hour="$h" --weather="$m" "--$renderer" --trace --bench="${DURATION:-6}" "$@"
 mv metrics.csv "$name.csv"
 mv frames.csv "$name.frames"
 if [[ -f resource-trend.csv ]];then mv resource-trend.csv "$name.trend";fi
 tail -1 "$name.csv"
 )
}
for test in 1920:1 1920:4 2560:4; do
 for entry in new:3 old:3 old:4 new:4;do
  measure "${entry%:*}" "${test%:*}" "${test#*:}" "${entry#*:}" gdi 17.5
 done
done
