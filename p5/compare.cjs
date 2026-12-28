const sharp=require('sharp')
const fs=require('node:fs')
const folder='build/stills/'
const dir='build/compare/'
fs.mkdirSync(dir,{recursive:true})
async function sheet(name,items,cols,w,h){
  let pieces=[]
  for (const [n,item] of items.entries()){
    const [file,title,region]=item
    const top=Math.floor(n/cols)*(h+50), left=n%cols*w
    let input=sharp(folder+file+'.png')
    if(region)input=input.extract(region)
    else input=input.resize(w,h,{fit:'fill'})
    pieces.push({input:await input.png().toBuffer(),left,top})
    const label=Buffer.from('<svg width="'+w+'" height="50" xmlns="http://www.w3.org/2000/svg"><text x="18" y="33" font-size="21" font-family="Noto Sans CJK SC" fill="#f6eee0">'+title+'</text></svg>')
    pieces.push({input:label,top:top+h,left})
  }
  const canvas={width:cols*w,height:Math.ceil(items.length/cols)*(h+50),channels:3,background:'#163439'}
  await sharp({create:canvas}).composite(pieces).jpeg({quality:95,chromaSubsampling:'4:4:4'}).toFile(dir+name+'.jpg')
}
async function compare(){
 await sheet('weather',[
  ['sunny','晴'],['cloudy','多云'],['grey','阴'],['drizzle','小雨'],['rain','大雨'],['fog','雾'],
  ['clearing','雨后放晴'],['thunder','雷雨'],['snow','冬雪 · 1 月 15 日']
 ],3,720,405)
 await sheet('hours',[
  ['dawn','04:39 · 晨曦'],['morning','08:00 · 上午'],['noon','12:00 · 正午'],['sunny','16:00 · 午后'],
  ['sunset','18:45 · 日落前'],['blue','19:15 · 暮色'],['night','23:30 · 深夜'],['rain','16:00 · 大雨自动开灯']
 ],2,800,450)
 await sheet('season',[['january','1 月 15 日'],['march','3 月 15 日'],['sunny','6 月 21 日']],1,960,540)
 if(fs.existsSync(folder+'p4-1.png'))await sheet('versions',[
  ['p4-1','P4 · 晴'],['sunny','P5 · 晴'],['p4-4','P4 · 大雨'],['rain','P5 · 大雨']
 ],2,960,540)
 const crops=[]
 for(const [x,y,name] of [[226,546,'窗纱'],[293,283,'窗框'],[359,983,'桌椅与书本'],[1005,404,'粉笔板书'],[185,153,'树叶']]){
   for(const [file,k] of [['sunny',1],['master',2]]){
     crops.push([file,name+(k===1?' · 1080p':' · 4K'),{left:x*k-180,top:y*k-90,width:360,height:180}])
   }
 }
 await sheet('crops',crops,2,360,180)
 const detail=[]
 for(const [name,x,y] of [['窗框投影',868,900],['桌面',505,830],['薄纱透射',310,507],['黑板',640,360],['地面反射',975,939],['灯具',630,140]]){
   for(const file of ['sunny','rain'])detail.push([file,name+(file==='rain'?' · 大雨':' · 晴'),{left:x-260,top:y-128,width:520,height:256}])
 }
 await sheet('light',detail,2,520,256)
}
compare().catch(err=>{console.error(err);process.exitCode=1})
