// Contact sheets for small screens. Only the wallpaper margins are cropped.
const {chromium}=require('playwright');
const fs=require('node:fs');
const folder=process.env.OUT||'review';
const src=(p,mime='image/jpeg')=>'data:'+mime+';base64,'+fs.readFileSync(p).toString('base64');
const names={A:'晴窗',B:'风铃',C:'星轨'};
const labels={day:'日间　09:36',eve:'黄昏　18:52',night:'夜间　21:18'};
const times=['day','eve','night'];
const entries=[
 ['phone','时间与光影',['A-day','B-eve','C-night']],
 ['phone-board','中考倒计时',['A-board','B-board','C-board']],
 ['phone-room','教室环境',['A-room','B-room','C-room']],
 ['phone-B','风铃 · 一日三景',['B-day','B-eve','B-night']]
];
function sheet(title,ids){
 const pieces=ids.map((id,i)=>{
   const [s,t]=id.split('-');
   return '<section><header><img src="'+src('assets/icon-'+s+'.svg','image/svg+xml')+'"><b>'+s+'　'+names[s]+'</b><span>'+ (labels[t]||labels[times[i]])+'</span></header>'+
   '<div class="detail"><img src="'+src(folder+'/'+id+'.jpg')+'"></div></section>';
 }).join('');
 return '<!doctype html><html lang="zh-Hans"><meta charset="utf-8"><style>'+
 '*{box-sizing:border-box}body{margin:0;padding:34px 34px 0;background:linear-gradient(158deg,#f3faff,#fff5ec 45%,#e1ebfa);color:#1d364f;font:26px "Liberation Sans","Noto Sans CJK SC"}'+
 '.name{font:700 43px "Noto Serif CJK SC";letter-spacing:3px;margin-bottom:4px} .name em{font:25px "Liberation Sans","Noto Sans CJK SC";letter-spacing:1px;margin-left:25px;color:#54677f}'+
 '.name,header,footer{display:flex;align-items:center} .name span{margin-left:auto;font:500 26px "Noto Sans CJK SC";letter-spacing:1px}'+
 'section{padding-top:16px}header{height:72px;padding:0 4px 14px;gap:17px}header img{height:52px;filter:drop-shadow(0 4px 6px #16345922)}header b{font:600 30px "Noto Sans CJK SC"}header span{margin-left:auto;font-size:25px;letter-spacing:1px;color:#4b637c}'+
 '.detail{height:605px;overflow:hidden;display:grid;place-items:center;position:relative;box-shadow:0 12px 22px -14px #20365955;border-radius:25px}'+
 '.detail img{height:695px;position:absolute}footer{height:77px;justify-content:space-between;font-size:22px;letter-spacing:1px;color:#405774}'+
 '</style><body><div class="name">六月之约<em>P3.1　琉璃窗语</em><span>'+title+'</span></div>'+pieces+
 '<footer><span>上海　2027.06.21　夏至试映</span><span>设计稿　/　128 天为排版示例</span></footer></body></html>';
}
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',headless:true,args:['--no-sandbox','--disable-dev-shm-usage','--disable-gpu','--force-color-profile=srgb','--hide-scrollbars']});
 try{
  for(const [key,title,ids] of entries){
   const page=await browser.newPage({viewport:{width:1080,height:2150}});
   await page.setContent(sheet(title,ids));
   await page.evaluate(async()=>{await document.fonts.ready;await Promise.all([...document.images].map(i=>i.decode()))});
   await page.screenshot({path:folder+'/'+key+'.jpg',fullPage:true,type:'jpeg',quality:91});
   console.log(key,await page.evaluate(()=>[document.body.scrollWidth,document.body.scrollHeight]));
   await page.close();
  }
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
