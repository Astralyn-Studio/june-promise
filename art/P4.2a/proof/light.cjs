// Relative luminance sampled at P3 chalk cores only, no JPEG or resampling after drawing.
const sharp=require('sharp'),{spawnSync}=require('child_process')
const [exe,p3,jpf]=process.argv.slice(2)
const u=Array.from({length:256},(_,i)=>i<=10?i/3294.6:((i/255+.055)/1.055)**2.4)
function L(a,i){return .2126*u[a[i+2]]+.7152*u[a[i+1]]+.0722*u[a[i]]}
;(async()=>{
for(let t of ['clear','cloud','rain','dusk','night','neutral']){
const a=await sharp('plates/'+t+'.png').resize(1672,941,{fit:'fill'}).ensureAlpha().raw().toBuffer()
for(let i=0;i<a.length;i+=4){let r=a[i];a[i]=a[i+2];a[i+2]=r}
const result=spawnSync(exe,[jpf,p3+'/windbell/atlas.bin',128,-1,0],{input:a,maxBuffer:9000000})
if(result.status!==0)throw Error(result.stderr.toString())
const b=result.stdout,values=[]
for(let i=0;i<a.length;i+=4){
if(b[i+2]>a[i+2]&&b[i+2]>=220)values.push((.05+L(b,i))/(.05+L(a,i)))
}
values.sort((a,b)=>a-b)
console.log(t,values.length,...[0,.05,.50].map(q=>values[Math.floor(q*values.length)].toFixed(2)))
}
})()
