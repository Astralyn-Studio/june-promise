#!/bin/bash
# Run inside a disposable 3840x2160 Wine desktop, public test point at 330 degrees.
set -euo pipefail
version=$1
cd "$version"
run(){
 local w=$1 weather=$2 hour=$3 day=$4 backend=$5
 shift 5
 local args=(--offline "--size=${w}x$((w*9/16))" "--preview=$day" "--hour=$hour" "--weather=$weather" "--$backend")
 if [[ $w == 3840 ]];then args+=(--fullscreen);fi
 timeout 95 wine64 JunePromise.exe "${args[@]}" "$@"
}
bench(){
 for width in 1920 2560 3840;do
  for mode in 1 4; do
   key="../perf/$version-$width-$mode"
   run "$width" "$mode" 17.5 20270621 gdi --bench=8 --trace
   mv metrics.csv "$key.csv"
   mv frames.csv "$key.frames"
   tail -1 "$key.csv"
  done
 done
}
shot(){
 local name="../art/$version-$1-$2-$3-$4-$5"
 run "$@" --snapshot --test-ink
 cat snapshot.txt
 if [ "$5" = gl ];then grep -q '^GL layers' snapshot.txt;else grep -q '^GDI' snapshot.txt;fi
 test "$(stat -c %s snapshot.bgra)" -eq $(($1*$1*9/4))
 mv snapshot.txt "$name.txt"
 mv snapshot.bgra "$name.raw"
}
if [[ ${2:-} == bench ]];then bench;exit;fi
for w in 3840 1920 2560;do
 for m in 1 4;do shot "$w" "$m" 17.5 20270621 gdi;done
done
for m in 2 3 5 6 7 8 9;do shot 1920 "$m" 17.5 20270621 gdi;done
for h in 4.6 9 12 15 18.7 19.45 0;do shot 1920 1 "$h" 20270621 gdi;done
shot 1920 1 15 20270121 gdi
shot 1920 1 20 20270621 gdi
if [[ $version == new ]];then
 for w in 1920 3840;do
  for m in 1 4;do shot "$w" "$m" 17.5 20270621 gl;done
 done
 shot 1920 1 20 20270621 gl
fi
