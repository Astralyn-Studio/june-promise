// Review page layout only. All plates remain unmodified.
const sharp=require('sharp')
const files=['reference/P3-day.jpg',...['A-clear','B-day','C-day','A-night','B-rain','C-sunset'].map(n=>'paintings/'+n+'.png')]
const labels=['P3   风铃原景','A   晴空盛夏','B   微风手记','C   六月余晖']
const notes=['教室底图  /  日景','晴空与纱帘','翻页和压花','树影里的纸飞机']
const paper='#f7f4eb', ink='#163d42',jade='#42716d',orange='#ce7649',white='#fffbef'
let items=[]
function txt(x,y,s,str,col=ink,serif=false){
const svg='<svg width="'+Math.ceil((str.length+2)*s*1.05)+'" height="'+(s*2)+'" xmlns="http://www.w3.org/2000/svg"><text x="0" y="'+s+'" font-family="Noto '+(serif?'Serif':'Sans')+' CJK SC" font-size="'+s+'" font-weight="'+(serif?'bold':'normal')+'" fill="'+col+'">'+str+'</text></svg>'
items.push({input:Buffer.from(svg),left:x,top:y})
}
async function plate(i,x,y,w,h,box){
let a=sharp(files[i])
if(box)a=a.extract(box)
else a=a.resize(w,h,{fit:'contain',background:paper})
items.push({input:await a.png().toBuffer(),left:x,top:y})
}
async function save(name,width,height,background=paper){
await sharp({create:{width,height,channels:3,background}}).composite(items).jpeg({quality:96,chromaSubsampling:'4:4:4'}).toFile('review/'+name+'.jpg')
items=[]
}
function title(head,sub){txt(52,30,50,head,ink,true);txt(55,101,23,sub,jade)}
;(async()=>{
title('六月之约   /   同一间教室的夏天','光阴绘卷     P4.1      ·      日景对照      /      相同视点、左窗晨光      ·      板书为排版示例')
for(let i=0;i<4;i++){
const x=56+1224*(i%2), y=166+758*Math.floor(i/2)
txt(x,y,32,labels[i],ink,true);txt(x+267,y+8,22,notes[i],jade)
await plate(i,x,y+55,1200,676)
}
await save('Morning',2536,1710)
title('落在窗边的笔触','四组原尺寸局部      /      每格高度 300 像素      ·      从上至下依次为 P3、A、B、C')
const areas=[[0,248,'01    窗纱与远山'],[270,233,'02    绣球与叶影'],[585,225,'03    粉笔与板面'],[55,641,'04    摊开的笔记本']]
areas.forEach((box,j)=>txt(150+j*518-(j===2?100:0),165,24,box[2],ink,true))
for(let i=0;i<4;i++){
const y=224+i*318
txt(45,y+115,36,['P3','A','B','C'][i],jade,true)
for(let j=0;j<4;j++){let [left,top]=areas[j];await plate(i,150+j*518-(j===2?100:0),y,0,0,{left,top,width:[500,400,600,500][j],height:300})}
}
await save('Details',2258,1530)
txt(54,32,48,'放学之后',white,true);txt(318,51,23,'光阴绘卷     /     三个独立的傍晚与夜晚', '#b3cdc8')
for(let j=0;j<3;j++){
const i=6-j,y=143+569*j
await plate(i,54,y,948,534)
txt(1040,y+119,22,['C    /    六月余晖','B    /    微风手记','A    /    晴空盛夏'][j],'#f5b086')
txt(1040,y+174,42,['最后一束光','雨后蓝调','窗边新月'][j],white,true)
txt(1040,y+272,23,['纸飞机停在明暗交界。','书页还没有落下。','远处的灯一盏盏亮起。'][j],'#b3cdc8')
}
await save('AfterSchool',1390,1868,'#102e37')
})().catch(e=>{console.error(e);process.exitCode=1})
