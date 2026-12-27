// Proof sheet of six frames rendered by the production environment code.
const sharp=require("sharp")
async function main(){
 const layers=[]
 let svg='<svg xmlns="http://www.w3.org/2000/svg" width="1776" height="1750"><g font-family="Noto Sans CJK SC, sans-serif">'
 const label=(x,y,msg,px,color='#fcf1d7')=>svg+='<text x="'+x+'" y="'+y+'" font-size="'+px+'" fill="'+color+'">'+msg+'</text>'
 label(40,68,'六月之约　 /　浦东的窗景',42)
 label(1030,65,'2027.06.21　16:00　 ·　窗向 260°　 ·　天气试映',28,'#bddddc')
 const names=['晴天','多云','阴天','大雨','降雪','雾天']
 for(let i=0;i<6;i++){
  let left=40+i%2*860,top=110+Math.floor(i/2)*540
  layers.push({input:await sharp('pudong/screens/'+(i+1)+'.jpg').resize(836,470,{fit:'fill'}).png().toBuffer(),left,top})
  label(left,top+510,'0'+(i+1),23,'#8bbaba')
  label(left+58,top+511,names[i],28)
 }
 layers.push({input:Buffer.from(svg+'</g></svg>'),left:0,top:0})
 await sharp({create:{width:1776,height:1750,channels:3,background:'#142736'}}).composite(layers).jpeg({quality:94,chromaSubsampling:'4:4:4'}).toFile('pudong/screens/weather.jpg')
}
main().catch(e=>{console.error(e);process.exitCode=1})
