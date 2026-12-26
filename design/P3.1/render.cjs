const fs = require('node:fs');
const {chromium} = require('playwright');
function proof(id) {
  const read=p=>fs.readFileSync(p,'utf8');
  const css=read('src/art.css').replace(/url\(\.\.\/assets\/(.*?)\)/g,(_,file)=>{
    let ext=file.endsWith('.png')?'png':'jpeg';
    return 'url(data:image/'+ext+';base64,'+fs.readFileSync('assets/'+file).toString('base64')+')';
  });
  const scripts=['assets/solar.js','identity.js','src/views.js'].map(read).join('\n');
  return '<!doctype html><html lang="zh-Hans"><meta charset="utf-8"><style>'+css+'</style><body><div id="scene"></div><script>window.sceneId='+JSON.stringify(id)+';'+scripts+'</script></body></html>';
}
const path = require('node:path');
const all=['A','B','C'].flatMap((d,i)=>['day','eve','night'].map(t=>d+'-'+t).concat(d+'-board',d+'-room',d+'-menu'));
(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM || '/usr/bin/chromium',headless:true,args:['--no-sandbox','--disable-dev-shm-usage','--force-color-profile=srgb','--hide-scrollbars','--disable-gpu']});
  try{
    const makePage=()=>browser.newPage({viewport:{width:1440,height:810},deviceScaleFactor:Number(process.env.SCALE||8/3)});
    const folder=process.env.OUT||'review';
    fs.mkdirSync(folder,{recursive:true});
    for(const id of process.argv.length>2?process.argv.slice(2):all){
      const page=await makePage();
      page.on("pageerror",err=>console.log(err));
      await page.setContent(proof(id));
      await page.evaluate(async()=>{await document.fonts.ready;await Promise.all([...document.images].map(i=>i.decode()));});
      await page.waitForSelector('.glass',{timeout:3000});
      const bad=await page.evaluate(()=>[...document.querySelectorAll('label,.label,.button,.segment,.data,.metric,.field,.navEntry,.title,.row')].filter(e=>e.clientWidth&&e.scrollWidth>e.clientWidth+2).map(e=>[e.innerText,e.clientWidth,e.scrollWidth]));
      await page.screenshot({path:folder+'/'+id+'.jpg',type:'jpeg',quality:96});
      console.log(id,bad);
      if(id==='A-day')for(const key of ['A','B','C'])fs.writeFileSync('assets/icon-'+key+'.svg',await page.evaluate(i=>emblem(i,512),key));
      await page.close();
    }
  }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
