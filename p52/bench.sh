#!/usr/bin/env bash
# Run in the chosen binary directory under a single 3840x2160 X server.
set -euo pipefail
wineserver64 -p240 || true
for size in 1920x1080 2560x1440 3840x2160; do
 for mode in 1 4 5 7; do
  args=(--offline --size="$size" --gdi --bench=8 --weather="$mode" --preview=20270621 --hour=17.5)
  if [[ $size == 3840x2160 ]]; then args+=(--fullscreen); fi
  timeout 45 wine64 JunePromise.exe "${args[@]}" &
  pid=$!
  while kill -0 "$pid" 2>/dev/null; do
   ps -C JunePromise.exe -o etimes=,rss= >> "$size-$mode.rss" || true
   sleep 1
  done
  wait "$pid"
  mv metrics.csv "$size-$mode.csv"
  tail -1 "$size-$mode.csv"
 done
done
