// Compile static inputs, not rendered frames. Keep original source plates untouched.
const fs=require('fs'),sharp=require('sharp')
const array=[Buffer.from('JP50')]
function write(bytes){let n=Buffer.alloc(4);n.writeUInt32LE(bytes.length);array.push(n,bytes)}
write(fs.readFileSync('pudong/chalk.zst'))
async function pack(){
const materials=[]
const painted=await require('../p5/master.cjs')(b=>materials.push(b))
const low=await sharp('art/P4.2a/plates/neutral.png').resize(1672,941,{fit:'fill'}).blur(5).ensureAlpha().raw().toBuffer()
for(let name of ['neutral','window','night','dusk']){
 let a=sharp(name==='window'?'pudong/window.png':'art/P4.2a/plates/'+name+'.png').resize(1672,941,{fit:'fill'})
 if(name==='window'||name==='neutral')a=sharp(painted,{raw:{width:1672,height:941,channels:3}})
 if(name==='window')a=a.extract({left:0,top:0,width:384,height:576})
 if(name==='dusk'||name==='night')a=a.blur(5)
 const data=await a.ensureAlpha().raw().toBuffer()
 if(name==='night'||name==='dusk'){
   for(let i=0;i<data.length;i++)data[i]=Math.min(255,Math.round(104*(data[i]+10)/(low[i]+10)))
 }
 for(let i=0;i<data.length;i+=4){let r=data[i];data[i]=data[i+2];data[i+2]=r;data[i+3]=0}
 write(require('zlib').zstdCompressSync(data))
}
materials.forEach(write)
fs.writeFileSync('build/pudong.partial',Buffer.concat(array))
fs.renameSync('build/pudong.partial','build/pudong.bin')
}
pack().catch(e=>{console.error(e);process.exitCode=1})
