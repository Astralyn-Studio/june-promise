const {chromium}=require('playwright'),assert=require('node:assert/strict'),path=require('path'),fs=require('fs')
;(async()=>{
const browser=await chromium.launch({executablePath:process.env.CHROMIUM||'/usr/bin/chromium',args:['--disable-gpu','--disable-dev-shm-usage']})
try{
for(const width of [1440,390]){
const page=await browser.newPage({viewport:{width,height:900},offline:true})
const errors=[]
page.on('pageerror',e=>errors.push(e.message))
// The test embeds the read-only fixtures so it needs no network or file: navigation privileges.
const images={}
for(const dir of ['paintings','reference'])for(const f of fs.readdirSync(path.join(__dirname,dir))){
const rel=dir+'/'+f
images[rel]='data:image/'+(f.endsWith('.jpg')?'jpeg':'png')+';base64,'+fs.readFileSync(path.join(__dirname,rel)).toString('base64')
}
await page.evaluate(images=>{
const proto=HTMLImageElement.prototype,prop=Object.getOwnPropertyDescriptor(proto,'src')
Object.defineProperty(proto,'src',{...prop,get(){return this.dataset.src},set(s){if(!images[s])throw Error(s);this.dataset.src=s;prop.set.call(this,images[s])}})
},images)
await page.setContent(fs.readFileSync(path.join(__dirname,'gallery.html'),'utf8'))
await page.waitForFunction(()=>document.querySelector('#art').naturalWidth>0)
for(let k=0;k<3;k++){
await page.locator('#options button').nth(k).click()
for(const id of ['day','mood']){
await page.click('#'+id)
for(const n of [0,1,...id==='mood'?[2]:[]]){
await page.selectOption('select',{index:n})
const data=await page.evaluate(async()=>{
const a=document.getElementById('art')
await Promise.all(Array.from(document.images).map(i=>i.decode()))
return [a.src,document.documentElement.scrollWidth,document.getElementById('source').getAttribute('href')]
})
assert.equal(data[0],data[2]);assert.ok(data[1]<=width)
assert.ok(data[0].endsWith((id==='mood'?['A-night','B-rain','C-sunset']:['A-clear','B-day','C-day'])[k]+'.png'))
if(n){await page.focus('#split');await page.keyboard.press('ArrowRight');assert.equal(await page.inputValue('#split'),'51');await page.keyboard.press('ArrowLeft')}
}
}
}
for(const f of await page.locator('footer a').evaluateAll(nodes=>nodes.map(n=>n.getAttribute('href'))))assert.ok(fs.existsSync(path.join(__dirname,f)))
assert.deepEqual(errors,[]);console.log(width+'px · 15 states OK')
await page.close()
}
}finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
