const sharp=require('sharp'),{spawnSync}=require('child_process')
const [exe,p3,jpf]=process.argv.slice(2)
;(async()=>{
const tiles=[]
for(const [row,tag] of ['dusk','night'].entries()){
const data=await sharp('plates/'+tag+'.png').resize(1672,941,{fit:'fill'}).ensureAlpha().raw().toBuffer()
function swap(b){for(let i=0;i<b.length;i+=4){const q=b[i];b[i]=b[i+2];b[i+2]=q;b[i+3]=255}return b}
swap(data)
for(const [col,s] of [100,92].entries()){
const r=spawnSync(exe,[jpf,p3+'/windbell/atlas.bin',128,-1,0,s],{input:data,maxBuffer:9000000})
if(r.status!==0)throw Error(r.stderr.toString())
tiles.push({left:12+col*720,top:12+row*304,input:await sharp(swap(r.stdout),{raw:{width:1672,height:941,channels:4}}).extract({left:520,top:224,width:708,height:292}).png().toBuffer()})
}
}
await sharp({create:{width:1452,height:620,channels:3,background:'#f8f6ee'}}).composite(tiles).jpeg({quality:89}).toFile('review/scale.jpg')
})()
