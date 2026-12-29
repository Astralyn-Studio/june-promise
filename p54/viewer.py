"""Single-file offline A/B viewer. Crops use the raw EXE frames, never the montage."""
from pathlib import Path
import base64,io,json,sys
from PIL import Image
from gallery import get
photos={}
def store(name,old,new):
    pair=[]
    for image in [old,new]:
        data=io.BytesIO()
        image.save(data,'WEBP',quality=91,method=3)
        pair.append('data:image/webp;base64,'+base64.b64encode(data.getvalue()).decode())
    photos[name]=pair
for name,m,x,y in [('纸页与铅笔',1,244,1730),('星轨手账',1,2990,1720),('雨滴与窗纱',4,26,785),('黑板与航迹',1,2220,585),('纸飞机',1,1500,1680),('花簇',1,1000,807)]:
    store(name,*(get(v,m,w=3840).crop((x,y,x+820,y+425)) for v in ['old','new']))
for label,m in zip(['晴天','多云','阴天','小雨','大雨','雷雨','大雾','降雪','雨夹雪'],[1,2,3,8,4,7,6,5,9]):
    store(label,*(get(v,m).crop((0,0,496,665)) for v in ['old','new']))
for label,t in zip(['04:36','09:00','12:00','15:00','17:30','18:42','19:27','20:00','00:00'],[4.6,9,12,15,17.5,18.7,19.45,20,0]):
    store(label,*(get(v,t=t).resize((1280,720),Image.Resampling.LANCZOS) for v in ['old','new']))
doc="""<!doctype html><html lang=zh-CN><meta charset=utf-8><meta name=viewport content="width=device-width, initial-scale=1"><title>六月之约 · 新旧画面手册</title>
<style>
*{box-sizing:border-box}body{margin:auto;background:#f8f4ea;color:#193936;font:16px/1.6 system-ui,sans-serif;max-width:1020px;padding:24px 16px 50px}header{margin:0 0 16px;border-bottom:1px solid #c0cbbd;padding:0 0 14px}small{font-weight:600;letter-spacing:.16em;color:#916344}h1{font:700 clamp(24px,5vw,39px)/1.4 serif;margin:5px 0}p{margin:6px 0;font-size:14px;color:#486258}nav{display:flex;gap:7px;flex-wrap:wrap;margin:10px 0}button{appearance:none;font:inherit;font-size:15px;border-radius:6px;border:1px solid #b5c2af;background:transparent;color:#234735;padding:6px 12px;cursor:pointer}button[aria-pressed=true]{background:#225248;border-color:#225248;color:white}
main{margin:18px auto 14px;max-width:100%}section{position:relative;background:#162c33;overflow:hidden;border-radius:6px}img{display:block;width:100%}#a{position:absolute;inset:0;clip-path:inset(0 50% 0 0)}#edge{position:absolute;width:2px;height:100%;top:0;background:white;left:50%;box-shadow:0 0 4px #0006}input{width:100%;accent-color:#215b50;cursor:ew-resize;margin:15px 0}footer{display:flex;justify-content:space-between;align-items:center;font-size:14px}label{font-size:14px}#slide{position:absolute;margin:0;inset:0;opacity:0;height:100%;touch-action:pan-y}#edge:after{content:"↔";position:absolute;top:48%;left:-17px;text-align:center;width:36px;height:36px;line-height:34px;color:#15483a;background:#fff;border-radius:50%;font-size:23px}article{border-top:1px solid #c0cbbd;padding-top:10px;margin-top:15px}b{font-weight:550}
</style>
<header><small>JUNE PROMISE　 /　 P5.4</small><h1>六月之约　·　极致画境</h1><p>同一机位、同一时刻。拖动画面上的白线比较细节。</p></header><nav id="sections"></nav><nav id="choose"></nav>
<main><section><img id=b alt=新版><img id=a alt=旧版><div id=edge></div><input id=slide type=range min=0 max=100 value=50 aria-label=移动新旧对照分界线></section>
<input id=adjust type=range min=0 max=100 value=50 aria-label=显示旧版的比例>
<footer><button id=old>旧版 0.6.3.2</button><button id=mid>对照</button><button id=now>新版 0.6.4</button></footer></main>
<article><b id=details></b><p>2027 年 6 月 21 日 · 上海浦东公开参考点 · 330° · 试映</p>
<p>Windows EXE 在 Wine 下的 GDI 静帧。天气为模拟输入，黑板 50 天为排版示例。页面采用 WebP 便于离线浏览，原始 PNG 另附。</p></article>
<script>
const data=PHOTOS, keys=Object.keys(data), el=id=>document.getElementById(id);
function split(value){el('adjust').value=el('slide').value=value;el('a').style.clipPath='inset(0 '+(100-value)+'% 0 0)';el('edge').style.left=value+'%';el('edge').style.opacity=value==0||value==100?0:1}
for (const id of ['adjust','slide'])el(id).oninput=e=>split(e.target.value);
el('old').onclick=()=>split(100);el('mid').onclick=()=>split(50);el('now').onclick=()=>split(0);
function choices(id,names,handler){const list=el(id);list.replaceChildren();for(const name of names){const b=document.createElement('button');b.textContent=name;b.onclick=()=>{for(const p of list.children)p.setAttribute('aria-pressed',p===b);handler(name)};list.append(b)}list.firstChild.click()}
choices('sections',['4K 局部','窗前天气','教室一日'],g=>{
 const crop=g==='4K 局部',weather=g==='窗前天气';
 choices('choose',crop?keys.slice(0,6):weather?keys.slice(6,15):keys.slice(15),n=>{
 const [x,y]=data[n];el('a').src=x;el('b').src=y;
 document.querySelector('main').style.width=weather?'min(100%, 420px)':'100%';
 el('details').textContent=crop?'4K 裁切 · 17:30 · '+(n==='雨滴与窗纱'?'大雨':'晴天'):weather?'1080p 窗边裁切 · 17:30 · '+n:'1080p 全景缩览 · '+n+' · 晴天'
 })})
</script></html>"""
Path(sys.argv[1],'compare.html').write_text(doc.replace('PHOTOS',json.dumps(photos,ensure_ascii=False)))
