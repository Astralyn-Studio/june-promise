set -euo pipefail
cd "$1"
for b in gdi gl; do
 for hr in 18 20 22 0 3 5 12;do
  file=../art/$1-$b-$hr
  [ -s "$file.png" ] && continue
  d=20270214; if (( hr<=5 ));then d=20270215;fi
  timeout 60 wine64 JunePromise.exe --offline --test-ink --snapshot --size=1920x1080 --weather=1 --preview=$d --hour="$hr" --"$b"
  cat snapshot.txt; if [ "$b" = gl ];then grep -q '^GL layers' snapshot.txt;else grep -q ^GDI snapshot.txt;fi
  mv snapshot.txt "$file.txt"
  convert -size 1920x1080 -depth 8 bgra:snapshot.bgra -alpha off "$file.png"
 done
done
