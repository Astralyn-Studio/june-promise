// Verify the local review artwork and navigation, not the Windows program.
const fs=require('node:fs'),assert=require('node:assert/strict'),vm=require('node:vm');
const {chromium}=require('playwright');
const sun=vm.runInNewContext(fs.readFileSync('assets/solar.js','utf8')+';sun');
assert.equal(sun.points.length,1441);
for(const [h,z] of sun.points)assert(h>=-90&&h<=90&&z>=0&&z<=360);
for(const key of ['rise','set']){
 const m=Math.floor(sun[key]);
 assert((sun.points[m][0]+.833)*(sun.points[m+1][0]+.833)<=0);
}
console.log('P2',sun.rise,sun.set,sun.set-sun.rise,[576,1132,1278].map(t=>sun.points[t]));
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',headless:true,args:['--no-sandbox','--disable-dev-shm-usage','--disable-gpu']});
 try{
  const page=await browser.newPage();
  const faults=[];
  page.on('pageerror',e=>faults.push(String(e)));
  await page.route('**/*',r=>{
    let url=new URL(r.request().url());
    const f=url.pathname.slice(1);
    if(url.host!=='review.invalid'||!/^(gallery\.html|review\/[a-zA-Z-]+\.jpg|assets\/icon-[ABC]\.svg)$/.test(f)){
      faults.push(url.href);return r.abort();
    }
    return r.fulfill({path:f});
  });
  await page.goto('https://review.invalid/gallery.html');
  for(const width of [1440,390]){
   await page.setViewportSize({width,height:width===390?844:810});
   assert(await page.evaluate(()=>document.body.scrollWidth<=innerWidth));
   for(let i=0;i<3;i++){
    await page.locator('#direction button').nth(i).click();
    for(let j=0;j<6;j++){
     await page.locator('#page button').nth(j).click();
     const s='review/'+'ABC'[i]+'-'+['day','eve','night','board','room','menu'][j]+'.jpg';
     const check=await page.evaluate(async()=>{
      const a=document.getElementById('art');await a.decode();
      return [a.getAttribute('src'),a.naturalWidth,a.naturalHeight,document.getElementById('master').getAttribute('href'),document.getElementById('file').getAttribute('href')];
     });
     assert.deepEqual(check,[s,3840,2160,s,s]);
    }
   }
   await page.keyboard.press('ArrowRight');await page.keyboard.press('ArrowDown');
   assert.equal(await page.locator('#art').getAttribute('src'),'review/A-day.jpg');
   console.log(width,'gallery OK, 18 masters + arrow wrap');
  }
  assert.deepEqual(faults,[]);
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
