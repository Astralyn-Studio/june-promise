set -eu
k=$1;shift
mkdir -p tests/"$k"
cd tests/"$k"
wine64 ../../portable/JunePromise.exe "$@" > session.log 2>&1 &
pid=$!
sleep 5
if kill -0 "$pid" 2>/dev/null;then
 xwininfo -root -tree |grep '六月之约' |head -2 >window.log || true
 cat /proc/"$pid"/status |grep -E 'VmHWM|VmRSS|VmPeak|RssAnon|Threads' >memory.log || true
fi
wait "$pid"
cat metrics.csv
