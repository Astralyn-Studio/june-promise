#!/bin/bash
# Dedicated test prefix only, no real user profile.
set -euo pipefail
test "${P3_FIXTURE:-}" = 1
base="$WINEPREFIX/drive_c/users/$USER/AppData/Local/JunePromise"
target=$base-Windbell/settings.ini
test ! -e "$target" && test ! -e "$target.bak" || { echo "Choose an unused P3 profile"; exit 3; }
result=$PWD/tests/p3/flow
mkdir -p "$result"
: >"$result/titles.log"
sha256sum "$base"/settings.ini* >build/legacy-before
start(){
 wine64 portable/JunePromise.exe --gdi --preview=20270621 --hour=18.86667 --fullscreen >>build/controls.log 2>&1 &
 pid=$!
 for i in $(seq 1 250);do id=$(xdotool search --onlyvisible --name '六月之约'|head -1||true);[ -z "$id" ]||break;sleep .1;done
 test -n "$id"
 xdotool windowfocus "$id"
 sleep .6
}
shot(){ sleep .42; import -window root -silent -quality 94 "build/flow-$1.jpg"; }
click(){ xdotool mousemove "$1" "$2" click 1; sleep .18; }
key(){ xdotool key "$1"; sleep .25; }
enter(){ xdotool type --delay 55 "$1"; key Return; }
save(){ click 1153 690;sleep .25; }
title(){ id=$(xdotool search --onlyvisible --name 六月之约 |head -1); xdotool getwindowname "$id" | tee -a "$result/titles.log"; }
stop(){ key alt+F4; wait "$pid"; }
start
title
key s
click 374 312; enter 20270229; shot invalid; key Escape
click 368 312; enter 20271231
click 383 622; enter 0830
click 932 500; click 1010 549; click 859 604
save; shot preview; title
cp "$target" "$result/board.txt"
click 1180 205;save;title
click 1180 205;save
click 731 119
click 490 426;click 1111 555;save
cp "$target" "$result/east.txt"
click 1162 497;enter 275;click 1171 555;save;shot lamp
click 1180 616;title;click 1180 616
click 831 118;click 977 291;click 1178 443;click 1181 521;save
click 932 120;click 1161 289;click 1170 367;click 1173 443;save
cp "$target" "$result/prefs.txt"
key t
click 832 291;enter 20270321
click 1118 380;enter 0615
shot spring
key F7;shot details
click 771 665;shot cycle
key r;title;key Escape
key F11; sleep .4;key F11;sleep .45
xdotool mousemove 1062 172 click 3; sleep .35; key Down;key Return;shot keyboard
key Escape;stop
start;title
key s;shot restored
key Escape;key t;click 737 116;shot bearing
key Escape; key space; title;key space; key 1;title;key 2;title;key 3;title;key r;title;stop
cmp "$target" "$result/prefs.txt"
sha256sum --quiet -c build/legacy-before
mv "$target" build/p3-fixture.ini
mv "$target.bak" build/p3-fixture.bak
python3 - <<'PY'
import configparser
from pathlib import Path
folder=Path("tests/p3/flow")
for fn,expected in [('board',{'date':20271231,'visible':1,'examTime':510}), ('east',{'bearing':90,'lamps':1}), ('prefs',{'bearing':275,'lamps':2,'glass':0,'rate':15,'contrast':1,'fade':0,'motion':0,'theme':2,'date':20271231})]:
 a=configparser.ConfigParser();a.read(folder/(fn+'.txt'))
 for key,v in expected.items():
  actual=next(int(a[k][key]) for k in a.sections() if key in a[k])
  print(fn,key,actual,flush=True)
  assert actual==v
print('Persistence, relaunch, original P1 profile hash and stored values OK')
PY
