const fs = require('node:fs');
const {chromium} = require('playwright');
const {pathToFileURL} = require('node:url');
const path = require('node:path');
const all=['A','B','C'].flatMap((d,i)=>['day','eve','night'].map(t=>d+'-'+t).concat(d+'-board',d+'-room',d+'-menu'));
(async()=>{
  const browser=await chromium.launch({executablePath:process.env.CHROMIUM || '/usr/bin/chromium',headless:true,args:['--no-sandbox','--disable-dev-shm-usage','--force-color-profile=srgb','--hide-scrollbars','--disable-gpu']});
  try{
    const page=await browser.newPage({viewport:{width:1440,height:810},deviceScaleFactor:Number(process.env.SCALE||8/3)});
    page.on('pageerror',err=>console.log(err));
    const folder=process.env.OUT||'review';
    fs.mkdirSync(folder,{recursive:true});
    for(const id of process.argv.length>2?process.argv.slice(2):all){
      await page.goto(pathToFileURL(path.resolve('index.html')).href+'?view='+id);
      await page.evaluate(async()=>{await document.fonts.ready;await Promise.all([...document.images].map(i=>i.decode()));});
      await page.waitForSelector('.glass',{timeout:3000});
      const bad=await page.evaluate(()=>[...document.querySelectorAll('label,.label,.button,.segment,.data,.metric,.field,.navEntry,.title,.row')].filter(e=>e.clientWidth&&e.scrollWidth>e.clientWidth+2).map(e=>[e.innerText,e.clientWidth,e.scrollWidth]));
      await page.screenshot({path:folder+'/'+id+'.jpg',type:'jpeg',quality:96});
      console.log(id,bad);
    }
    if(!process.argv[2]){
      for(const id of ['A','B','C'])fs.writeFileSync('assets/icon-'+id+'.svg',await page.evaluate(i=>emblem(i,512),id));
    }
  }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
