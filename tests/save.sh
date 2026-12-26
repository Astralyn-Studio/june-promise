# For a temporary Wine test prefix only.
set -eu
mkdir -p tests/save
cd tests/save
base="$WINEPREFIX/drive_c/users/$USER/AppData/Local/JunePromise"
conf="$base-SolarP2/settings.ini"
test ! -f "$conf" && test ! -f "$conf.bak" || exit 6
sha256sum "$base"/settings.ini* >before
launch(){
 wine64 ../../portable/JunePromise.exe --fullscreen --gdi --preview=20270321 --hour=8 > session.log 2>&1 &
 pid=$!
 for i in $(seq 1 170);do id=$(xdotool search --onlyvisible --name '六月之约'|head -1 || true); if [ -n "$id" ];then break;fi;sleep .12;done
 test -n "$id";xdotool windowfocus "$id";sleep 1
}
launch
xdotool key t;sleep .65
xdotool key ctrl+a;xdotool type --delay 45 90;xdotool key Return;sleep .9
xdotool key s;sleep .7;xdotool key ctrl+a;xdotool type --delay 45 '2027-06-19';xdotool key Return;sleep 1.5
xdotool key alt+F4;wait "$pid"
cp "$conf" sample.ini;cp "$conf.bak" first.ini
launch
xwininfo -root -tree |grep '六月之约' > title.txt
xdotool key F7;sleep .7;import -window root -silent -quality 95 restored.jpg
xdotool key Return;sleep .5;xdotool key alt+F4;wait "$pid"
sha256sum -c before
grep -q bearing=90 sample.ini
grep -q date=20270619 sample.ini
grep -q date=0 first.ini
mv "$conf" last.ini
mv "$conf.bak" old.ini
