const sharp=require('sharp'),{spawnSync}=require('child_process'),fs=require('fs')
const [exe,p3,jpf]=process.argv.slice(2)
const tags=['clear','cloud','rain','dusk','night','neutral'],jpg={quality:86,chromaSubsampling:'4:2:0'}
const src=t=>'plates/'+t+'.png'
let log=''
async function run(tag,n=128,hour=-1,scan=0){
const data=await sharp(src(tag)).resize(1672,941,{fit:'fill'}).ensureAlpha().raw().toBuffer()
function swap(b){for(let i=0;i<b.length;i+=4){const q=b[i];b[i]=b[i+2];b[i+2]=q;b[i+3]=255}return b}
const r=spawnSync(exe,[jpf,p3+'/windbell/atlas.bin',n,hour,scan],{input:swap(data),maxBuffer:9000000})
let line=tag+' hour='+hour+' '+r.stderr.toString()
log+=line;process.stdout.write(line);if(r.status!==0)throw Error('host failed')
return sharp(swap(r.stdout),{raw:{width:hour<0?1672:1440,height:hour<0?941:810,channels:4}}).removeAlpha()
}
const fonts='Noto Serif CJK SC'
async function sheet(file,w,h,items){
let canvas=sharp({create:{width:w,height:h,channels:3,background:'#f8f6ee'}})
let layers=[]
for(let [a,x,y,b,c] of items){
let input=typeof a==='string'?Buffer.from('<svg width="'+(w-x)+'" height="'+(2*b)+'" xmlns="http://www.w3.org/2000/svg"><text x="0" y="'+b+'" font-family="'+fonts+'" font-size="'+b+'" font-weight="bold" fill="#173e42">'+a+'</text></svg>'):await a.png().toBuffer()
layers.push({input,left:x,top:y})
}
await canvas.composite(layers).jpeg(jpg).toFile('review/'+file+'.jpg')
}
;(async()=>{
let keys=[['六月之约    /    光阴绘卷     ·     P4.2a',32,14,34],['同一间教室，五种光景与一张中性底图     /     128 天为排版示例',34,67,18]]
let names=['01   晴天   ·   风翻开一页','02   阴天   ·   雨云压过远山','03   雨天   ·   窗上的水痕','04   黄昏   ·   纸飞机的落点','05   夜间   ·   晚自习的灯','06   中性底图   ·   柔和散射光']
for(let i=0;i<6;i++){
let t=tags[i],x=32+(i%2)*851,y=112+Math.floor(i/2)*540
let out=await run(t,128,-1,i===0?1:0)
if(i===0||i===3)await out.clone().jpeg({...jpg,quality:91}).toFile('review/'+t+'.jpg')
keys.push([names[i],x,y,22],[(i===5?sharp(src(t)):out).resize(832),x,y+40])
}
await sheet('weather',1747,1752,keys)
let ui=[['风铃    /    P3 绘制代码离屏预览',24,10,27]]
for(const [j,t,h] of [[0,'clear',10],[1,'dusk',18.6],[2,'night',21]]){
let out=await run(t,128,h)
ui.push([out.resize(1024),24,66+j*596])
}
await sheet('windbell',1072,1858,ui)
const test=[0,7,42,365,1280]
let chart=[['独立板书    /    合成测试',20,10,25]]
for(let i=0;i<5;i++){let out=await run(tags[i],test[i]);chart.push([out.extract({left:420,top:220,width:915,height:300}),20,60+i*310])}
await sheet('chalk',955,1610,chart)
fs.writeFileSync('proof/results.txt',log)
})().catch(e=>{console.error(e);process.exitCode=1})
