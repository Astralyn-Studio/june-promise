#!/bin/bash
# In a disposable test profile, from a separate EXE directory. Never use a private site configuration.
set -euo pipefail
mkdir -p ../art
wineserver64 -p300 || true
shot(){
 local what=$1 mode=$2 w=$3 day=$4 hour=$5 backend=$6
 local name="../art/$what-$w-$backend"
 local flags=()
 if [[ $w == 3840 ]];then flags+=(--fullscreen);fi
 timeout 70 wine64 JunePromise.exe --offline --test-ink --snapshot --size="${w}x$((w*9/16))" --weather="$mode" --preview="$day" --hour="$hour" "--$backend" "${flags[@]}"
 mv snapshot.bgra "$name.raw"
 mv snapshot.txt "$name.txt"
 cat "$name.txt"
 test "$(stat -c %s "$name.raw")" -eq $((w*w*9/4))
 if [[ $backend == gl ]];then grep -q '^GL layers' "$name.txt";else grep -q '^GDI' "$name.txt";fi
}
for b in gdi gl; do
 for w in 1920 2560 3840;do
  shot sun 1 $w 20270621 17.5 $b
  shot rain 4 $w 20270621 17.5 $b
 done
 shot night 1 1920 20270621 21 $b
 shot snow 5 1920 20270121 16 $b
 shot grey 3 1920 20270621 17.5 $b
 for m in 2 6 7 8 9;do shot w$m $m 1920 20270621 17.5 $b;done
done
for b in test-init test-fallback;do shot sun 1 1920 20270621 17.5 $b;done
timeout 270 wine64 JunePromise.exe --switches=100 --offline --size=1280x720 --preview=20270621 --hour=17.5 --weather=4
test "$(wc -l < switches.csv)" -eq 100
