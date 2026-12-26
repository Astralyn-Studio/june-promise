const view=window.sceneId||new URLSearchParams(location.search).get('view')||'A-day';
const [style,section]=view.split('-');
const type=['day','eve','night'].includes(section)?'time':section;
const theme=type==='time'?section:({A:'day',B:'eve',C:'night'})[style];
const mins={day:576,eve:1132,night:1278}[theme];
const [height,azimuth]=sun.points[mins];
const am=theme==='day';
const pad=n=>String(n).padStart(2,'0');
const clock=t=>pad(Math.floor(Math.round(t)/60))+':'+pad(Math.round(t)%60);
const length=Math.round(sun.set-sun.rise);
const fraction=100*mins/1440;
const title={time:'时间与光影',board:'中考倒计时',room:'教室环境'}[type];
const scene=document.getElementById('scene');
scene.className=style+' '+theme+' '+type;
scene.style.setProperty('--progress',fraction+'%');
for(const event of ['rise','set','dawn','dusk'])scene.style.setProperty('--'+event,100*sun[event]/1440+'%');
const nav=[
 ['calendar','中考倒计时','倒计时','board'],['sun','时间与光影','光影','time'],
 ['wind','教室环境','环境','room'],['display','显示与性能','显示'],
 ['sliders','常规设置','常规'],['info','关于软件','关于']
];
const closeKey=`<div class="close">${icon('close',21)}</div>`;
const mark=`<div class="brand">${emblem(style,44)}<div>六月之约<small>JUNE PROMISE</small></div></div>`;
const navLinks=nav.map(([glyph,name,short,id])=>`<div class="navEntry ${id===type?'on':''}">${icon(glyph,style==='C'?23:20)}${style==='A'?name:short}</div>`).join('');
const sky='<div class="sky"></div>';
function navigation(){
 if(style==='A')return `<aside>${mark}<nav>${navLinks}</nav><div class="railImage">${sky}</div><div class="plane">${icon('plane',35)}<svg viewBox="0 0 126 70"><path d="M1 51Q78 85 85 38Q87 18 71 23C50 34 85 60 118 5"/></svg></div></aside>`;
 if(style==='B')return `<header>${mark}<nav>${navLinks}</nav>${closeKey}</header>`;
 return `<aside class="glass">${emblem('C',43)}<nav>${navLinks}</nav></aside>`;
}
function seg(names,active=0){
 return `<div class="segment">${names.map((n,i)=>`<span class="${i===active?'sel':''}">${n}</span>`).join('')}</div>`;
}
const mode=seg([icon('clock',16)+'上海实时',icon('play',15)+'时间试映'],1);
const back=`<div class="back">${icon('home',16)}恢复实时<kbd>R</kbd></div>`;
const date=`<div class="field">${icon('calendar',18)}2027 年 6 月 21 日${icon('down',15)}</div>`;
const chips=['元旦','春季','夏至'].map((t,i)=>`<span class="chip ${i===2?'selected':''}">${t}</span>`).join('');
const keyTimes=[['rise','日出',clock(sun.rise)],['set','日落',clock(sun.set)],['sun','白昼',`${Math.floor(length/60)} 时 ${pad(length%60)} 分`],['height','高度角',height.toFixed(1)+'°'],['compass','方位角',azimuth.toFixed(1)+'°']];
function metrics(indices){
 return `<div class="metrics">${indices.map(i=>{
  const [glyph,name,val]=keyTimes[i];
  return `<section class="metric"><label>${icon(glyph,18)}${name}</label><div>${val.replace(/([时分])/g,'<small>$1</small>')}</div></section>`;
 }).join('')}</div>`;
}
function timeline(){
 const labels=[0,6,12,18,24].map(h=>`<span>${pad(h)}:00</span>`).join('');
 return `<div class="timeline"><div class="track"><i></i><b></b></div><div class="marks">${labels}</div></div>`;
}
function chart(width,horizon,scale,left,right){
 const portion=t=>left+t/1440*(width-left-right);
 // Orthographic vertical component, with the P2 apparent sunrise as zero.
 const projected=alt=>horizon-scale*82*(Math.sin(alt*Math.PI/180)+Math.sin(.833*Math.PI/180));
 const points=sun.points.map(([alt],i)=>[portion(i),projected(alt)]);
 const path=points.filter((p,i)=>i%3===0).map(p=>p.map(n=>n.toFixed(1)).join(',')).join(' ');
 const x=portion(mins),y=projected(height);
 const halo=height>=-.833;
 return `<svg viewBox="0 0 ${width} ${horizon+Math.ceil(scale*52)}" class="arc">
 <defs><linearGradient id="shine" x2="0" y2="1"><stop stop-color="#fff7a1" stop-opacity=".37"/><stop stop-color="#ffc26c" offset="1" stop-opacity="0"/></linearGradient>
 <filter id="blur" x="-200%" y="-200%" width="500%" height="500%"><feGaussianBlur stdDeviation="6"/></filter></defs>
 <path d="M${left} ${horizon}H${width-right}" opacity=".65" stroke="white" stroke-width="1" stroke-dasharray="4 5"/>
 <polygon points="${path}" fill="url(#shine)" opacity=".69"/>
 <polyline points="${path}" fill="none" stroke="#fff" opacity=".95" stroke-width="1.8" stroke-dasharray="4 5" stroke-linecap="round"/>
 <polyline points="${points.slice(Math.ceil(sun.rise),Math.min(mins,Math.floor(sun.set))+1).filter((p,i,a)=>i%2===0||i===a.length-1).map(p=>p.join(',')).join(' ')}" fill="none" stroke="#fff1ba" stroke-width="2.55"/>
 ${[sun.rise,sun.set].map(t=>`<circle cx="${portion(t)}" cy="${horizon}" r="4.2" fill="#fff4c2" stroke="#fff" stroke-width="2"/>`).join('')}
 <path d="M${x} ${y}V${horizon+Math.ceil(scale*48)}" stroke="white" stroke-dasharray="2 3" opacity=".7"/>
 <g transform="translate(${x} ${y}) scale(${halo?1:.77})"><circle r="16" fill="${halo?'#ffd047':'#9edaff'}" filter="url(#blur)"/>
 <circle r="15.5" stroke="white" opacity=".65" fill="none"/><circle r="9.6" fill="${halo?'#ffe075':'#c2faff'}" stroke="white" stroke-width="2.8"/></g></svg>`;
}
function foot(){
 return `<div class="foot"><span>试映期间，倒计时仍按上海实际日期计算</span>${back}</div>`;
}
function pageHeading(suffix){
 return `<div class="heading"><h1>${title}</h1>${suffix||''}${style==='B'?'':closeKey}</div>`;
}
function aTime(){
 return `${pageHeading(mode)}
 <div class="panorama">${sky}<div class="timeread"><div>${icon('pin',17)}上海 · 夏至</div><strong>${clock(mins)}</strong></div>
 ${chart(770,138,1.20,31,31)}${timeline()}</div>
 ${metrics([0,1,2,3,4])}
 <div class="daterow"><label>试映日期</label>${date}<div class="chips">${chips}</div></div>
 ${foot()}`;
}
function chime(){
 return `<svg class="chime" viewBox="0 0 112 282" fill="none">
 <defs><linearGradient id="glassLight" x2=".9" y2=".3"><stop stop-color="white" stop-opacity=".75"/><stop offset=".4" stop-color="#ffeae0" stop-opacity=".12"/><stop offset=".78" stop-color="#adeaff" stop-opacity=".34"/><stop offset="1" stop-color="#fff9ec" stop-opacity=".92"/></linearGradient>
 <linearGradient id="strip" x2=".8" y2="1"><stop stop-color="#fff8ec"/><stop offset="1" stop-color="#fdd7bb"/></linearGradient></defs>
 <path d="M63 -2V72M63 96v64" stroke="#503533" stroke-width="1.2"/>
 <circle cx="63" cy="66" r="4" fill="#be765c"/>
 <path d="M30 120Q21 91 39 75C54 60 75 63 87 77Q102 94 94 120Q63 112 30 120Z" stroke="#fff8e7" stroke-width="1.6" fill="url(#glassLight)"/>
 <path d="M31 120Q63 130 94 120Q65 112 31 120Z" stroke="#fff" stroke-width="1.4" fill="#fff" fill-opacity=".1"/>
 <path d="M37 96Q38 83 51 77" stroke="white" stroke-width="4" stroke-linecap="round"/>
 <circle cx="62" cy="119" r="5" fill="#e4945a"/><path d="M62 120V78" stroke="#fff4da" stroke-width=".9"/>
 <g transform="translate(78 102) rotate(20)" fill="#d77456">${[0,72,144,216,288].map(a=>`<path transform="rotate(${a})" d="M0 0Q-9-4 0-12Q8-5 0 0Z"/>`).join('')}<circle r="2.5" fill="#ffe29a"/></g>
 <path d="M63 150Q62 155 55 162" stroke="#673c43" stroke-width="1.3"/>
 <path d="M41 156L69 162Q56 223 30 264L4 252Q34 212 41 156Z" fill="url(#strip)" stroke="white" stroke-width="1"/>
 <path d="M46 175Q37 198 44 203Q45 187 57 187M32 222q-3 10-15 14q4-11 15-14Q39 208 47 208Q42 220 32 222" fill="#cc7d5c" opacity=".8"/>
 <circle cx="55" cy="164" r="2.7" fill="#995246"/></svg>`;
}
function bTime(){
 return `<div class="archSide"><div class="arch">${sky}${chart(392,258,1.94,0,0)}
 <div class="archText"><div>${icon('pin',18)}上海</div><strong>${clock(mins)}</strong><span>2027 年 6 月 21 日　夏至</span></div>
 </div>${chime()}</div>
 <div class="bRight">${pageHeading(mode)}
 <div class="bDate">${date}${back}</div>
 <div class="bTime">${icon('clock',19)}试映时刻 <strong>${clock(mins)}</strong>${icon('down',16)}</div>
 ${timeline()}
 ${metrics([0,1,2])}
 <div class="angles">${icon('height')}太阳高度 <b>${height.toFixed(1)}°</b><i></i>${icon('compass')}方位角 <b>${azimuth.toFixed(1)}°</b></div>
 <div class="presets">快速试映<div class="chips">${chips}</div></div>
 </div>`;
}
function polar(x,y,r,minutes){
 let a=minutes*Math.PI/720;
 return [x-r*Math.sin(a),y+r*Math.cos(a)];
}
function dial(){
 function ring(r,a,b){
   const p=t=>polar(225,225,r,t).join(' ');
   return `M${p(a)}A${r} ${r} 0 ${b-a>720?1:0} 1 ${p(b)}`;
 }
 const ticks=Array.from({length:120},(_,i)=>{
   const major=i%5===0;
   const t=i*12;
   const [x,y]=polar(225,225,211,t);
   const [u,v]=polar(225,225,major?198:205,t);
   const [tx,ty]=polar(225,225,181,t);
   return `<path d="M${x} ${y}L${u} ${v}" opacity="${major?.88:.4}" stroke-width="${major?1.9:1}"/>
     ${i%10===0?`<text x="${tx}" y="${ty+5}" stroke="none" fill="currentColor" font-size="14" text-anchor="middle">${pad(i/5)}</text>`:''}`;
 }).join('');
 const pin=(t,r,c)=>`<circle cx="${polar(225,225,218,t)[0]}" cy="${polar(225,225,218,t)[1]}" r="${r}" fill="${c}" stroke="#fff" stroke-width="1.3"/>`;
 return `<div class="orb">
   <div class="sphere">${sky}<div class="orbCaption"><div>${icon('pin',17)}上海　·　夏至</div><strong>${clock(mins)}</strong><span>${height<0?'日落后':mins<sun.noon?'上午':'下午'}　${height.toFixed(1)}°</span></div></div>
   <svg viewBox="0 0 450 450" class="orbit" stroke="currentColor" fill="none">
   <circle cx="225" cy="225" r="218" opacity=".21" stroke-width="4"/>
   <circle cx="225" cy="225" r="158" opacity=".3" stroke-width="1"/>
   ${ticks}
   <path d="${ring(218,sun.rise,sun.set)}" stroke="var(--gold)" stroke-width="4.6" stroke-linecap="round"/>
   <path d="${ring(218,sun.set,sun.rise+1440)}" stroke="var(--blue)" stroke-width="3.6"/>
   ${pin(sun.rise,4.8,'#ffd488')}${pin(sun.set,4.8,'#ffb979')}${pin(mins,11,'#ffffff55')}${pin(mins,7,'var(--gold)')}
   </svg>
 </div>`;
}
function cTime(){
 return `<div class="cHead">${mark}${mode}${closeKey}</div>
 <div class="cContent"><div class="leftDial">${dial()}<div class="legend"><i></i>白昼　${Math.floor(length/60)} 时 ${length%60} 分<i></i>夜间　${Math.floor((1440-length)/60)} 时 ${(1440-length)%60} 分</div></div>
 <div class="cRight"><h1>${title}</h1>
 <div class="timeFields">${date}<div class="field">${icon('clock',17)} ${clock(mins)} ${icon('down',16)}</div></div>
 ${metrics([0,1,3,4])}
 <div class="presets">快速试映<div class="chips">${chips}</div></div>
 ${back}
 </div></div>`;
}
function toggle(on=true){return `<span class="toggle ${on?'checked':''}"><b></b></span>`;}
function slider(value,position){
 return `<div class="slide"><i style="width:${position}%"></i></div><div class="num">${value}</div>`;
}
function calendar(){
 let days='';
 for(let j=-1;j<=33;j++){
   const n=j<=0?j+31:j>30?j-30:j;
   days+=`<span class="${j<1||j>30?'dim':''}">${n}</span>`;
 }
 return `<div class="calendar">
 <div class="calRow">${icon('prev',16)}<b>2027 年 6 月</b>${icon('next',16)}</div>
 <div class="week">${'日一二三四五六'.split('').map(t=>'<span>'+t+'</span>').join('')}</div>
 <div class="days">${days}</div></div>`;
}
function board(){
 return `${pageHeading('<span class="inlineToggle">显示倒计时 '+toggle()+'</span>')}
 <div class="formLayout"><div class="formLeft">
 <div class="groupName">中考首日</div><div class="field dateEmpty">${icon('calendar',17)}选择考试日期 ${icon('down',16)}</div>
 ${calendar()}
 <div class="hint">${icon('info',16)}请依据官方公布的日期填写</div>
 </div>
 <div class="formRight"><div class="groupName">板书预览<span class="example">排版示例</span></div>
 <div class="boardPreview"></div>
 <div class="row">字号 ${slider('100 %',84)}</div>
 <div class="row position">水平位置 ${slider('0',50)}</div>
 <div class="row position">垂直位置 ${slider('0',50)}</div>
 </div></div>
 <div class="formFoot"><span>尚未设置考试日期，当前显示 128 天示例</span><div class="reset">恢复默认</div><div class="button">保存设置</div></div>`;
}
function compass(){
 const endpoint=(angle,r)=>[160+r*Math.sin(angle*Math.PI/180),160-r*Math.cos(angle*Math.PI/180)];
 const ticks=Array.from({length:72},(_,i)=>{
   const a=i*5;
   return `<path d="M${endpoint(a,145)}L${endpoint(a,i%6?139:131)}" stroke="currentColor" opacity=".5" stroke-width="${i%6?1:2}"/>`;
 }).join('');
 const [sunx,suny]=endpoint(azimuth,89);
 return `<div class="compass"><svg viewBox="0 0 320 320">
 <circle cx="160" cy="160" r="151" stroke="currentColor" opacity=".25" fill="none"/>${ticks}
 <circle cx="160" cy="160" r="89" stroke="currentColor" opacity=".4" fill="none" stroke-dasharray="1 4"/>
 <path d="M160 160L103 228A89 89 0 0 0 217 228Z" fill="var(--bearing)" opacity=".17"/>
 <path d="M160 160V249" stroke="var(--bearing)" stroke-width="3"/>
 <path d="M160 160L${sunx} ${suny}" stroke="#ec9b37" stroke-dasharray="4 4" stroke-width="1.8"/>
 ${['北','东','南','西'].map((t,i)=>`<text x="${endpoint(i*90,114)[0]}" y="${endpoint(i*90,114)[1]+6}" font-size="17" fill="currentColor" text-anchor="middle">${t}</text>`).join('')}
 <circle cx="${sunx}" cy="${suny}" r="9" fill="#ffbb50" stroke="white" stroke-width="2.3"/>
 <circle cx="160" cy="249" r="9" fill="var(--bearing)" stroke="white" stroke-width="2.3"/>
 <circle cx="160" cy="160" r="43" fill="var(--chip)" stroke="var(--edge)"/>
 <text x="160" y="168" text-anchor="middle" font-size="23" font-weight="500" fill="currentColor">180°</text></svg></div>`;
}
function room(){
 return `${pageHeading('<span class="inlineToggle">'+icon('clock',17)+' 夏至试映　'+clock(mins)+'</span>')}
 <div class="formLayout roomGrid"><div class="formLeft">
 ${compass()}<div class="legend"><i></i>太阳 ${azimuth.toFixed(1)}°<i></i>左窗朝南</div></div>
 <div class="formRight"><div class="thumb"></div>
 <div class="row">左窗朝向<div class="num">180°</div></div>
 <div class="row">教室顶灯${seg(['自动','开','关'])}</div>
 <div class="row">播放环境动画${toggle()}</div></div></div>
 <div class="formFoot"><span>拖动罗盘上的方向点，预览入射光变化</span><div class="reset">恢复默认</div><div class="button">保存设置</div></div>`;
}
function menu(){
 const rows=[['calendar','中考倒计时','S'],['sun','时间与光影','T'],['compass','天文数据','F7'],['home','恢复上海实时','R'],['pause','暂停动画','空格'],['expand','切换全屏','F11'],['sliders','常规设置',''],['exit','退出','Alt + F4']];
 return `<div class="menu glass">${mark}${rows.map(([g,name,key],i)=>`${[0,4,7].includes(i)?'<hr>':''}<div class="menuItem ${i===1?'on':''}">${icon(g,18)}${name}<small>${key}</small></div>`).join('')}</div>`;
}
function mount(){
 const pages={time:{A:aTime,B:bTime,C:cTime}[style],room,board};
 const page=type==='menu'?menu():`<div class="window ${style==='C'?'':'glass'}">${navigation()}<main class="${style==='C'?'glass':''}">${pages[type]()}</main></div>`;
 scene.innerHTML=`<div class="roomArt"></div>${page}`;
}
mount();
function fit(){
 scene.style.transform='translate(-50%,-50%) scale('+Math.min(innerWidth/1440,innerHeight/810)+')';
}
fit();
window.addEventListener('resize',fit);
