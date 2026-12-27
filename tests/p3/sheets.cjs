const fs=require('fs'),{chromium}=require('playwright');
(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',args:['--disable-dev-shm-usage','--no-sandbox','--disable-gpu']});
 try{
 for(const [file,width,title,rows] of [
 ['Compare',1600,'时间与光影',[['P2-light','Solar P2','v0.3.0　原设置窗口'],['dusk','风铃 P3','v0.4.0　光影设置中心']]],
 ['Board-Compare',1600,'中考倒计时',[['P2-board','Solar P2','v0.3.0　原设置窗口'],['board','风铃 P3','v0.4.0　板书实时预览']]],
 ['Themes',1080,'风铃 · 一日三景',[['day','日间','09:36'],['dusk','黄昏','18:52'],['night','夜间','21:18']]]]){
  const page=await b.newPage({viewport:{width,height:1280}});
  const images=rows.map(([key,label,time])=>'<section><div>'+label+'<small>'+time+'</small></div><img src="data:image/jpeg;base64,'+fs.readFileSync('tests/p3/screens/'+key+'.jpg').toString('base64')+'"></section>').join('');
  const html='<!doctype html><html lang="zh-Hans"><meta charset="utf-8"><style>'+
    'body{font:500 32px "Noto Sans CJK SC";margin:0;padding:35px 40px;background:linear-gradient(132deg,#e1f3ff,#fff3e9 48%,#dddff3);color:#1d364c}h1,div,footer{display:flex;justify-content:space-between;align-items:center}h1{margin:0 0 14px;font:700 50px "Noto Serif CJK SC";letter-spacing:4px}h1 span{letter-spacing:2px;font:500 31px "Noto Sans CJK SC"}div{padding:20px 0}small{font-size:26px;font-weight:400;color:#364d63}img{display:block;width:100%;border-radius:19px;box-shadow:0 12px 23px -17px #1d364c88}footer{margin-top:32px;font-size:22px;color:#3a5569}</style><body><h1>六月之约<span>'+title+'</span></h1>'+images+'<footer>Windows x64　/　Wine 10 实际运行截图<span>上海　2027.06.21　试映</span></footer></body></html>';
  await page.setContent(html);
  await page.evaluate(()=>Promise.all([...document.images].map(p=>p.decode())));
  await page.screenshot({fullPage:true,type:'jpeg',quality:94,path:'tests/p3/'+file+'.jpg'});await page.close()
 }
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
