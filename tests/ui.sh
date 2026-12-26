set -eu
mkdir -p tests/ui
wine64 portable/JunePromise.exe --fullscreen --gdi --preview=20270101 --hour=8 >tests/ui/wine.log 2>&1 &
pid=$!
for i in $(seq 1 160);do id=$(xdotool search --onlyvisible --name '六月之约'|head -1 || true); if [ -n "$id" ];then break;fi;sleep .12;done
test -n "$id"
xdotool windowfocus "$id"
shot(){ sleep 1; import -window root -silent -quality 96 tests/ui/"$1".jpg; }
shot winter
xdotool key F7;shot details
xdotool key Return;sleep .5;xdotool key t;shot settings
xdotool key Escape;sleep .5;xdotool key 3;shot summer
xdotool key r;shot live
xwininfo -root -tree|grep 六月 > tests/ui/title.txt
xdotool key alt+F4
wait $pid
