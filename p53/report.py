"""Run from the evidence root, with trace, fixed and optionally new, rc subdirectories."""
from pathlib import Path
import csv,itertools,statistics as st
from PIL import Image,ImageDraw,ImageFont
def rows(path):
    with path.open() as f:return list(csv.DictReader(f))
def save(path,data):
    with open(path,'w') as f:
        w=csv.DictWriter(f,fieldnames=data[0].keys(),lineterminator='\n')
        w.writeheader()
        w.writerows(data)
runs={}
summary=[]
stages=[]
for rev in ['trace','new','rc','fixed']:
    for path in sorted(Path(rev).glob('*.frames')):
        key=path.stem
        run=rows(path.with_suffix('.csv'))[0]
        data=rows(path)
        assert len(data)==int(run['intervals'])
        values={k:[float(r[k]) for r in data] for k in data[0]}
        dt=values['interval']
        runs[rev,key]=values
        brief={'rev':rev,'scene':key,**run}
        for threshold,label in [(100/3,'33_33'),(50,'50'),(67,'67')]:
            slow=[v>threshold for v in dt]
            brief['over_'+label]=sum(slow)
            brief['streak_'+label]=max([sum(g) for b,g in itertools.groupby(slow) if b]+[0])
        brief['cpu_ms_per_frame']=round(float(run['cpu_pct_of_one_core'])*10/float(run['present_fps']),2)
        summary.append(brief)
        for group in ['all','project','other']:
            idx=[i for i,v in enumerate(values['projection']) if group=='all' or (v>.3)==(group=='project')]
            if not idx:continue
            stages.append({'rev':rev,'scene':key,'group':group,'frames':len(idx),**{k:round(st.mean(x[i] for i in idx),3) for k,x in values.items()}})
save('summary.csv',summary)
save('stages.csv',stages)
def median(rev):
    ds=[r for r in summary if r['rev']==rev and r['scene'] in ['3840-1-cap','3840-1-repeat2','3840-1-repeat3']]
    assert len(ds)==3
    return sorted(ds,key=lambda r:float(r['present_fps']))[1]
bg='#10272a'
grid='#315052'
ink='#f4f1e7'
mint='#76dec1'
sand='#f9bd74'
plot=Image.new('RGB',(1400,950),bg)
d=ImageDraw.Draw(plot)
def txt(x,y,s,n=23,c=ink):
    font=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc',n,index=2)
    d.text((x,y),s,font=font,fill=c)
txt(54,33,'4K 晴天夕照    /    帧间隔实测',42)
txt(55,107,'GDI   ·   Wine 10   ·   2027.06.21   17:30   ·   330°   ·   各取三次限帧短测中 FPS 居中的一次',25,mint)
for i,rev in enumerate(['trace','fixed']):
    r=median(rev)
    v=runs[rev,r['scene']]['interval']
    y=204+354*i
    color=[sand,mint][i]
    txt(55,y-30,'0.6.'+str(2+i)+'     '+r['present_fps']+' FPS      P95  '+r['interval_p95_ms']+' ms      P99  '+r['p99_ms']+' ms      >50 ms   '+str(r['over_50'])+' / '+str(len(v)),26,color)
    for t in [0,33.33,67,100,133,166]:
        h=y+274-1.37*t
        d.line((136,h,1342,h),fill=grid if t!=33.33 else '#799894',width=2)
        txt(59,h-16,str(round(t,1)),19)
    pts=[(136+1206*x/sum(v),y+274-1.37*min(z,180)) for x,z in zip(itertools.accumulate(v),v)]
    d.line(pts,fill=color,width=3)
    for a in range(6):txt(126+239*a,y+281,str(a)+' s',18)
txt(55,900,'纵轴为毫秒，超过 180 ms 的尖峰按上沿显示。每组预热 1.5 秒。完整记录见 CSV。',21,'#abc9c3')
plot.save('times.png')
def pick(rev,scene):
    if scene=='3840-1-cap':return median(rev)
    return next(r for r in summary if r['rev']==rev and r['scene']==scene)
def stat(r):
    return ' / '.join(str(round(float(r[k]),2)) for k in ['present_fps','interval_p95_ms','p99_ms','cpu_pct_of_one_core','peak_working_set_MiB'])
with open('matrix.md','w') as f:
    print('## 限帧对照\n\n每格依次为平均 FPS、P95 毫秒、P99 毫秒、CPU 单核百分比、采样峰值工作集 MiB。4K 晴天取三次 FPS 居中那一轮，其余各一轮。短测存在调度波动。\n\n|合成宽度|场景|旧版加计时|候选包|\n|---|---|---|---|',file=f)
    for w in [1920,2560,3840]:
        for mode,weather in [(1,'夕照'),(4,'大雨'),(5,'雪'),(7,'雷雨强风')]:
            vals=[stat(pick(v,f'{w}-{mode}-cap')) for v in ['trace','fixed']]
            print('|',w,'|',weather,'|',vals[0],'|',vals[1],'|',file=f)
    print('\n## 独立试验\n\n|条件|原始指标（同上）|\n|---|---|',file=f)
    for r in summary:
        if r['rev'] in ('new','rc') or r['scene'].endswith('cap'):continue
        print('|',r['rev'],r['scene'],'|',stat(r),'|',file=f)
