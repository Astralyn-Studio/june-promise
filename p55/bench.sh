#!/bin/bash
set -euo pipefail
measure(){
 local v=$1 w=$2 m=$3 rnd=$4 renderer=$5 h=$6
 shift 6
 local name="../perf/$rnd-$w-$m-$renderer-$v"
 if [[ $w == 3840 ]];then set -- "$@" --fullscreen;fi
 (
 cd "$v"
 timeout 75 wine64 JunePromise.exe --offline --size="${w}x$((w*9/16))" --preview=20270621 --hour="$h" --weather="$m" "--$renderer" --trace --bench="${DURATION:-6}" "$@"
 mv metrics.csv "$name.csv"
 mv frames.csv "$name.frames"
 tail -1 "$name.csv"
 )
}
case $1 in
 base)
 for w in 3840 1920 2560; do for m in 1 4;do measure old "$w" "$m" base gdi 17.5;done;done
 measure old 1920 1 compat gdi 17.5 --compat
 measure old 1920 4 eco gdi 17.5 --eco
 measure old 1920 1 base gl 17.5;;
 pairs)
 for w in 3840 1920 2560; do
  for m in 1 4;do
   for entry in old:1 new:1 new:2 old:2;do
    measure "${entry%:*}" "$w" "$m" "${entry#*:}" gdi 17.5
   done
  done
 done;;
esac
