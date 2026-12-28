"""Pack a standalone mobile comparison of the measured frames, no external requests."""
from pathlib import Path
import base64,json,csv,io,statistics
from PIL import Image
def encode(p):
    if p.suffix=='.png' and p.parent.name=='frames':
        buf=io.BytesIO()
        im=Image.open(p)
        im.save(buf,format='JPEG',quality=94,subsampling=0)
        kind='jpeg'
        data=buf.getvalue()
    else:
        kind='png'
        data=p.read_bytes()
    return 'data:image/'+kind+';base64,'+base64.b64encode(data).decode()
frames=[[encode(Path('frames')/f'{k}-1920-{b}.png') for b in ('old','gdi','gl')] for k in ['sun','grey','rain','snow','night']]
records=list(csv.DictReader(open('summary.csv')))
def metric(r):
    return '/'.join(f'{float(r[k]):.1f}' for k in ('present_fps','p99_ms','cpu_pct_of_one_core'))
rows=[]
for w in [1920,2560,3840]:
    for mode,s in [(1,'夕照'),(4,'大雨'),(5,'雪'),(7,'雷雨')]:
        t=[]
        for key in ['trace','fixed']:
            filters=[f'{w}-{mode}-cap']
            if w==3840 and mode==1:filters.extend(['3840-1-repeat2','3840-1-repeat3'])
            ds=[r for r in records if r['rev']==key and r['scene'] in filters]
            t.append(metric(sorted(ds,key=lambda r:float(r['present_fps']))[len(ds)//2]))
        rows.append(f'<tr><td>{w*9//16}p {s}</td><td>{t[0]}</td><td>{t[1]}</td></tr>')
template="""<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>六月之约 · 渲染革新</title>
<style>
*{box-sizing:border-box}body{max-width:980px;margin:auto;background:#11282d;color:#fff7df;font:16px/1.6 system-ui;padding:4vw 3vw 12vw}
h1{font:600 clamp(24px,4vw,38px) serif;margin:.2em 0}h2{margin:2em 0 .3em;font-size:21px}small, p{color:#c0d5cd}small{letter-spacing:.12em}p{font-size:14px}nav{display:flex;gap:6px;margin:16px 0;flex-wrap:wrap}
button,select{background:#27444a;color:inherit;padding:9px 12px;border:0;border-radius:6px;font-size:14px}
button[aria-pressed=true]{color:#11282d;background:#ffcf87}
figure{margin:0;position:relative;aspect-ratio:16/9;overflow:hidden;border-radius:7px}
img{display:block;width:100%}figure img{position:absolute}figure i{height:100%;width:2px;position:absolute;top:0;left:50%;background:#fff8df}
label{display:flex;align-items:center;justify-content:space-between;font-size:14px;margin-top:15px}input{width:100%;accent-color:#ffcf87;height:32px}
table{width:100%;font:clamp(11px,3vw,16px)/2.4 system-ui;font-variant-numeric:tabular-nums;border-collapse:collapse;text-align:left}
td,th{border-bottom:1px solid #456064}th,tr td:last-child{color:#ffcf87}tr:nth-child(4n+2){background:#1d373c}
</style>
<small>JUNE PROMISE　/　P5.3</small><h1>六月之约 · 渲染革新</h1>
<p>同一机位与光线。拖动滑块查看分界两侧，或切换新版后端。试映中的 50 天仅用于检查板书。</p>
<nav id="tabs"></nav><figure><img id="before" alt="旧版"><img id="after" alt="新版"><i id="rule"></i></figure>
<label>左侧 · 0.6.2 <select aria-label="右侧版本" id="backend"><option value="2">右侧 · 0.6.3 软件 GL</option><option value="1">右侧 · 0.6.3 GDI</option></select></label>
<input type="range" id="cut" aria-label="画面对照分界" value="50"><p id="when"></p>
<h2>同机帧率与长帧</h2>
<p>每格为平均 FPS / P99 毫秒 / 单核 CPU 百分比。Wine 10、GDI，预热 1.5 秒后采样 5 秒。4K 晴天取三轮 FPS 居中的一轮。各档均含完整效果。</p>
<table><tr><th>场景</th><th>0.6.2 加计时</th><th>0.6.3</th></tr>@ROWS@</table>
<p>固定 2027.06.21 17:30，雪为模拟压力输入。4K 晴天仍有长帧。软件 GL 验证了着色器功能，未测物理显卡。</p>
<img alt="帧间隔曲线" src="@TIMES@">
<h2>4K 局部原像素</h2><p>双指缩放查看。底图与光场分辨率为 1672 × 941，最终合成为 3840 × 2160。</p>
<img alt="窗框、桌面、笔触、窗纱和水滴" src="@CROPS@">
<script>
const el=id=>document.getElementById(id), data=@FRAME@;let n=0;
function split(){let a=el('cut').value+'%';el('after').style.clipPath='inset(0 0 0 '+a+')';el('rule').style.left=a}
function refresh(){el('before').src=data[n][0];el('after').src=data[n][el('backend').value];
el('when').textContent='上海时间 2027.'+(n===3?'01.21 16:00':n===4?'06.21 21:00':'06.21 17:30')+'  ·  330°  ·  模拟天气  ·  固定步长静帧，JPEG 预览';
[...el('tabs').children].forEach((b,i)=>b.setAttribute('aria-pressed',i===n));split()}
;['晴天','阴天','大雨','降雪','夜间'].forEach((s,i)=>{const b=document.createElement('button');b.textContent=s;b.onclick=()=>{n=i;refresh()};el('tabs').appendChild(b)})
el('cut').oninput=split;el('backend').onchange=refresh;refresh();
</script></html>"""
Path('review.html').write_text(template.replace('@FRAME@',json.dumps(frames)).replace('@ROWS@',''.join(rows)).replace('@TIMES@',encode(Path('times.png'))).replace('@CROPS@',encode(Path('crops.png'))))
