const sharp=require('sharp')
const pics=['../P4.1/reference/P3-day.jpg','../P4.1/paintings/B-day.png','review/clear.jpg']
const names=['P3   /   风铃','P4.1   /   微风手记','P4.2a   /   融合精修']
async function make(detail){
let parts=[]
function label(left,top,str,size){
 parts.push({input:Buffer.from('<svg xmlns="http://www.w3.org/2000/svg" width="'+(w-left)+'" height="'+(2*size)+'"><text x="0" y="'+size+'" font-family="Noto Serif CJK SC" font-weight="bold" font-size="'+size+'" fill="#18434a">'+str+'</text></svg>'),left,top})
}
const w=detail?1560:1060,h=detail?1460:1990
label(26,10,detail?'窗纱、绣球、桌边光影与翻页    /    原尺寸局部':'六月之约    /    从风铃到光阴绘卷',32)
for(let i=0;i<3;i++){
 const top=75+(detail?460:635)*i
 label(28,top,names[i],23)
 if(!detail)parts.push({input:await sharp(pics[i]).resize(1000).png().toBuffer(),left:30,top:top+42})
 else{
 const rect=[[0,160,345],[352,196,342],[705,541,332],[75,541,451]]
 let left=26
 for(const [x,y,width] of rect){
 parts.push({input:await sharp(i===2?'plates/clear.png':pics[i]).extract({left:x,top:y,width,height:400}).png().toBuffer(),left,top:top+40})
 left+=width+12
 }
 }
}
await sharp({create:{width:w,height:h,channels:3,background:'#f8f6ee'}}).composite(parts).jpeg({quality:87,chromaSubsampling:'4:2:0'}).toFile('review/'+(detail?'details':'timeline')+'.jpg')
}
make(false).then(()=>make(true)).catch(e=>{console.error(e);process.exitCode=1})
