"""Run after bench.sh pairs. Include both runs, even when timing regresses."""
import csv, pathlib, statistics as st, sys
root=pathlib.Path(sys.argv[1])
def sample(name):
 with (root/(name+'.csv')).open() as f:
  row=list(csv.DictReader(f))[0]
 with (root/(name+'.frames')).open() as f:
  frames=[list(map(float,r)) for r in list(csv.reader(f))[1:]]
 assert row['renderer']=='GDI' and row['client_w']==row['composition_width']
 assert len(frames)==int(row['intervals']) and float(row['elapsed_s'])>=6
 return [float(row[x]) for x in ('intervals','elapsed_s','present_fps','cpu_pct_of_one_core','peak_working_set_MiB','p50_ms','interval_p95_ms','p99_ms')]+[st.mean(sum(x[:12]) for x in frames)]
print('''## 新旧交替实测

每格分别按旧、新、新、旧运行，以下为两轮的中位数，帧数和时长为合计。旧为 v0.6.4，新为 v0.6.5。两者均锁定同一内部尺寸，未开启节能或人工降档。工作为各阶段墙钟耗时均值，含 GDI 提交。CPU 单核计 100%，峰值为采样工作集。P50、P95、P99 衡量提交间隔，均为毫秒。

|宽度|天气|版本|帧|秒|FPS|CPU %|MiB|P50|P95|P99|工作 ms|工作变化|
|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|''')
for w in (1920,2560,3840):
 for m,weather in ((1,'晴'),(4,'大雨')):
  prior=None
  for v,label in (('old','旧'),('new','新')):
   rows=[sample(f'{r}-{w}-{m}-gdi-{v}') for r in (1,2)]
   values=[(sum if j<2 else st.median)(pair) for j,pair in enumerate(zip(*rows))]
   work=values[-1]
   change=f'{(work/prior-1)*100:+.1f}%' if prior else '—'
   prior=work
   print('',w,weather,label,int(values[0]),*[f'{n:.2f}' for n in values[1:]],change,'',sep='|')
