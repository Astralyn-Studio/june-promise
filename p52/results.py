"""Summarize the raw benchmark rows. No averaging across resolutions or backends."""
import csv, sys
from pathlib import Path
base=Path(sys.argv[1])
folder=Path('p52/evidence')
folder.mkdir(exist_ok=True)
weather={1:'晴天夕照',4:'大雨',5:'降雪',7:'雷雨强风'}
def sample(version,size,mode):
 stem=f'{size}-{mode}'
 path=base/version/(stem+'.csv')
 row=next(csv.DictReader(path.open()))
 assert row['renderer']=='GDI' and int(row['composition_width'])==int(size.split('x')[0])
 assert float(row['elapsed_s'])>=8
 rss=[list(map(int,line.split())) for line in path.with_suffix('.rss').read_text().splitlines()]
 return [version,weather[mode],*row.values(),rss[-1][-1]]
rows=[]
out=['## 同机运行时成绩','','|合成档|模拟天气|旧 FPS|新 FPS|新间隔 P95 毫秒|最慢间隔 毫秒|CPU 单核 %|工作集峰值 MiB|','|---|---|---:|---:|---:|---:|---:|---:|']
for size in ['1920x1080','2560x1440','3840x2160']:
 for mode in weather:
  a,b=(sample(v,size,mode) for v in ('old','rc'))
  rows.extend([a,b])
  line=[size,weather[mode],*(f'{float(k):.2f}' for k in (a[9],b[9],b[11],b[12],b[14],b[15]))]
  out.append('|'+'|'.join(line)+'|')
with (folder/'bench.csv').open('w',encoding='utf-8-sig') as f:
 w=csv.writer(f,lineterminator="\n")
 w.writerow(['version','weather']+next(csv.reader((base/'old/1920x1080-1.csv').open()))+['linux_last_rss_KiB'])
 w.writerows(rows)
print('\n'.join(out))
