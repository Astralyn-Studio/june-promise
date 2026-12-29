// Original line and wash artwork. Control points refer to the 1671×941
// camera plate. Rasterization happens once at print size, before lighting.
const fs = require('node:fs')
const folder = 'build/p54'
const layers = {}
const ink = '#43324a'
let paths = [], seed = 603
function random() {
  seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0
  return seed / 4294967296
}
function add(mark) { paths.push(mark) }
function stroke(d, color, width=1, opacity=1) {
  add(`<path d="${d}" stroke="${color}" stroke-width="${width}" opacity="${opacity}" fill="none"/>`)
}
function paint(d, color, opacity=1, line='none', width=.85) {
  add(`<path d="${d}" fill="${color}" stroke="${line}" stroke-width="${width}" opacity="${opacity}"/>`)
}
function oval(x,y,rx,ry,c,opacity=1) {
  add(`<ellipse cx="${x}" cy="${y}" rx="${rx}" ry="${ry}" fill="${c}" opacity="${opacity}"/>`)
}
function gradient(name, colors, axis='x') {
  const stops = colors.map((c,i)=>`<stop offset="${i/(colors.length-1)}" stop-color="${c}"/>`).join('')
  add(`<defs><linearGradient id="${name}" x2="${axis==='x'?1:0}" y2="${axis==='x'?0:1}">${stops}</linearGradient></defs>`)
}
function wash(name,c) {
  add(`<defs><radialGradient id="${name}"><stop stop-color="${c}"/><stop offset="1" stop-color="${c}" stop-opacity="0"/></radialGradient></defs>`)
}
function begin(id, d){
  add(`<clipPath id="${id}"><path d="${d}"/></clipPath><g clip-path="url(#${id})">`)
}
function save(name) {
  const body=paths.join('\n')
  const svg=`<svg xmlns="http://www.w3.org/2000/svg" width="3840" height="2160" viewBox="0 0 1671 941" preserveAspectRatio="none" stroke-linejoin="round" stroke-linecap="round">${body}</svg>`
  fs.writeFileSync(folder+'/'+name+'.svg',svg)
  layers[name]=Buffer.from(svg)
  paths=[]
}
function interior(){
  wash('shadow','#221c3b')
  wash('soft','#fff2cb')
  for(const [x,l] of [[410,269],[989,270]]){
    oval(x+131,114,210,34,'url(#soft)',.25)
    stroke(`M${x+2} 111h${l-5}m-5 12h-${l-15}`,ink,1.1,.77)
    stroke(`M${x+10} 118h${l-20}`,'#fff8da',2.3,.9)
    for(let u=x+18;u<x+l-10;u+=5)stroke(`M${u} 103l-.76 5`,ink,.46,.55)
  }
  // Enamel, suspended moulding, notice pins and door beading.
  for(const d of ['M322 105H1465','M1467 107V515','M442 237V503','M1319 238V504','M426 514H1333','M1527 161L1668 91','M1538 270L1672 225','M1550 278V484','M1337 278V419H1454','M687 145V219H969']){
    stroke(d,'#22324b',1.75,.46)
    stroke(d,'#ffe8bc',.64,.96)
  }
  for(const [x,y] of [[1374,300],[1420,295],[1379,360],[1420,353]]){
    oval(x+1,y+.9,3,2,'url(#shadow)',.66)
    oval(x,y,1.32,1.28,'#be5344')
    oval(x-.4,y-.7,.6,.41,'#fff1c2')
  }
  for(const [x,y] of [[705,749],[690,780],[672,835],[652,884],[634,937],[934,729],[945,748],[961,776],[972,786],[990,841],[1010,882],[1028,929]]){
    oval(x+6,y,26,5.8,'url(#shadow)',.74)
    oval(x+1,y-1,8,2.2,'url(#shadow)',.9)
    stroke(`M${x-4} ${y-7}q4 1 8 0`,'#a5bfd7',.6,.63)
    stroke(`M${x-3} ${y-9}l-.2 -21`,'#edf6ff',.7,.76)
  }
  // Recessed perspective joints, retaining the watercolour of the original tiles.
  begin('aisle','M708 661H923L1030 941H615Z')
  for(const y of [689,717,755,790,831,886]){
    stroke(`M596 ${y}h482`,'#374365',1.3,.48)
    stroke(`M596 ${y+1.15}h482`,'#fcf3e4',.72,.67)
  }
  for(const x of [676,835,994]){
    const dx=(x-835)*.91
    stroke(`M${x} 660l${dx} 281`,'#4f5774',1.1,.63)
    stroke(`M${x+1.1} 660l${dx} 281`,'#fff4df',.72,.6)
  }
  oval(780,835,91,227,'url(#soft)',.33)
  oval(857,854,65,13,'url(#shadow)',.67)
  add('</g>')
  // Actual folds and tucked underside of the paper plane.
  paint('M811 847L891 815L858 864L846 851L838 855L839 851Z','#fcf7ed',1,ink,1.3)
  paint('M812 847L890 816L839 850Z','#d1daee')
  paint('M839 850L890 816L845 850L839 854Z','#6a7094')
  paint('M846 850L890 816L858 862Z','#eef1fc')
  stroke('M814 846L889 816L847 850L858 861','#fffef4',1.18)
  stroke('M859 859L875 838','#abb3d1',.6)
  save('interior')
}
function board(){
  wash('chalk','#c2dfd8')
  // Long, incomplete arcs left by a felt eraser, clustered at the ends.
  begin('slate','M440 241H1316V502H666V425H536V482H440Z')
  for(const [x,y,r,sign] of [[464,333,132,1],[1084,292,203,-1],[722,458,216,1],[449,260,195,1],[1030,444,238,-1]]){
    oval(x+r*.5,y,r*.71,55,'url(#chalk)',.045)
    for(let n=0;n<84;n++){
      const h=y+random()*39
      const u=x+random()*r*.28
      stroke(`M${u} ${h}q${r*.4} ${sign*34} ${r*(.48+random()*.44)} ${sign*6}`,'#b0d1cb',.3+random()*1.8,.012+random()*.018)
    }
  }
  add('</g>')
  // A short chalk trail ending at the painted plane, safely outside the countdown.
  for(let j=0;j<2;j++)add(`<path d="M1161 414C1237 402 1233 357 1211 365C1180 378 1234 411 1270 358" stroke="#f2eac1" stroke-width="${1.2-j*.6}" stroke-dasharray="5 5.8" opacity=".63" fill="none" transform="translate(0 ${j*.8})"/>`)
  for(const [x,y,r] of [[1240,332,4],[1279,307,3],[1162,393,2.6],[1227,429,3.2],[1253,393,1.7]]){
    paint(`M${x} ${y-r*1.3}q0 ${r*1.26} ${r} ${r*1.3}q-${r} 0 -${r} ${r*1.3}q0 -${r*1.3} -${r} -${r*1.3}q${r} 0 ${r} -${r*1.3}`,'#ffebac',.88)
  }
  stroke('M1262 350L1305 332L1287 364L1277 359L1271 364V354Z M1271 354L1305 332L1276 357','#ffffe3',.97,.88)
  for(const [x,c] of [[667,'#faf4db'],[689,'#ffb3b8'],[704,'#b3dcf4']]){
    stroke(`M${x} 504h13`,'#192c36',5,.8)
    stroke(`M${x} 503h12`,c,3.8)
    stroke(`M${x} 502h11`,'white',.73)
  }
  stroke('M427 507H1330M434 233H1321','#ffefcc',.81,.94)
  save('slate')
}
function desks(){
  gradient('maple',['#efbb89','#f4c99c','#f2bf89','#e6a46c'],'y')
  gradient('edge',['#9b5634','#df9953','#ae643a','#8c4b30'])
  wash('gleam','#fff3c9')
  wash('shade','#261636')
  // Rear and near corners are independent for every desk. Books and chairs
  // occluding the surface will be cut back to the painting below.
  const tops=[
    [44,322,-20,230,705,751],[403,645,342,612,705,751],
    [1030,1294,1069,1370,705,751],[1367,1594,1460,1674,701,751],
    [167,569,6,512,815,928],[1117,1497,1206,1665,815,928],
    [315,458,246,405,642,672],[528,676,487,655,642,672],
    [980,1143,1005,1201,643,672],[1242,1382,1294,1463,642,670],
    [25,226,-45,153,628,655],[1563,1675,1638,1740,652,676]
  ]
  for(const [i,[l,r,a,b,t,h]] of tops.entries()){
    let d=`M${l+4} ${t}H${r-3}Q${r+2} ${t} ${r-1} ${t+4}L${b+2} ${h-2}Q${b} ${h} ${b-5} ${h}H${a+4}Q${a-4} ${h} ${a} ${h-4}L${l-2} ${t+3}Q${l} ${t} ${l+4} ${t}Z`
    const thick=h>700?10:6
    paint(`M${a-1} ${h-2}L${b+2} ${h-3}v${thick}q-1 4 -7 4H${a+6}q-7 0 -7 -5Z`,'url(#edge)',1,'#603a32',1.4)
    paint(d,'url(#maple)',.96,'#713e2f',2)
    begin('desktop'+i,d)
    oval((l+r)/2,t+(h-t)*.27,.52*(r-l),h-t,'url(#gleam)',.44)
    // Tapered fibres turn around a knot. Widest washes form bands of heartwood.
    const knot=.21+random()*.55
    for(let j=0;j<110;j++){
      const v=random(),y=t+(h-t)*v
      const x0=l+(a-l)*v,x1=r+(b-r)*v
      const x=x0+random()*(x1-x0),len=(.04+random()*.46)*(x1-x0)
      const angle=(random()-.5)*4, w=random()**3*2+.18
      paint(`M${x} ${y}q${len*.45} ${angle} ${len} 0q-${len*.56} ${angle+w} -${len} 0`,random()<.57?'#ab582a':'#fff4ca',.10+random()*.22)
    }
    const x0=(l+a)*.5+(r-l)*knot
    for(let j=0;j<6;j++){
      const y=(h+t)/2+j*.8
      stroke(`M${x0-59} ${y}q35 -1 48 ${j*.5-2.3}t26 0t43 0`,'#b36e44',.48,.36)
    }
    stroke(`M${l} ${t+2}H${r}M${a} ${h-2}H${b}`,'#fff4c9',1.18,.94)
    stroke(`M${l+2} ${t+2}L${a+3} ${h-1}M${r-3} ${t}L${b-3} ${h}`,'#fff4c9',1.63,.87)
    add('</g>')
    for(let n=0;n<15;n++){
      const x=a+random()*(b-a)
      stroke(`M${x} ${h+1}l${random()*6} .2`,'#fff1c9',.8,.62)
    }
  }
  save('maple')
}
function paper(){
  wash('penumbra','#291632')
  oval(290,899,195,31,'url(#penumbra)',.74)
  gradient('leaf',['#fff5da','#fff8eb','#ead7c9','#c2abb0'])
  gradient('fold',['#b6a1a4','#f9e9d6','#fff8e8','#f6ebde'])
  gradient('curl',['#afa1a8','#efe0d6','#fffef4','#fcf0e0'],'y')
  const left='M126 905L210 830Q301 813 315 830Q286 864 268 908Q257 897 126 905Z'
  const right='M268 908Q288 863 315 830L442 834L408 908Q297 900 268 908Z'
  for(let i=5;i>=0;i--){
    add('<g transform="translate(0 '+i+')">')
    for(const [d,c] of [[left,'leaf'],[right,'fold']])paint(d,i?'#ead9c8':'url(#'+c+')',1,i?'#947170':'#68484b',i?.56:1.14)
    add('</g>')
  }
  // Rule lines follow the paper around the binding. The raised sheet casts a cool shadow.
  for(let j=0;j<12;j++){
    let v=j/12,y=834+v*66
    stroke('M'+(216-v*71)+' '+y+' Q'+(293-v*31)+' '+(y-11)+' '+(305-v*43)+' '+(y-3),'#897a96',.65,.62)
    stroke('M'+(320-v*44)+' '+(y+3)+' Q'+(336-v*41)+' '+(y-3)+' '+(429-v*33)+' '+(y+4),'#7f7197',.69,.55)
  }
  stroke('M227 830L155 900M416 839L390 899','#d99191',.64,.63)
  paint('M269 907Q296 841 320 829L421 832Q397 882 269 907','#685575',.23)
  paint('M268 907Q294 845 317 825Q370 801 417 782Q424 834 380 852Q302 874 268 907Z','url(#curl)',1,'#805c55',1)
  stroke('M269 906Q295 844 318 826L416 783','#fffff8',1.4)
  for(let i=0;i<8;i++)stroke('M'+(319-i*5)+' '+(831+i*8)+' Q388 '+(806+i*5)+' '+(409-i*4)+' '+(796+i*8),'#ba9a9b',.68,.46)
  add('<g transform="translate(187 881) rotate(-21)">')
  stroke('M3 4H109','#654259',9,.35)
  paint('M0 0L14 -4.6H107Q115 0 107 4.6H14Z','#faad32',1,'#74392a',1.24)
  paint('M11 1H107V4H13Z','#b64824')
  stroke('M14 -2H98','#fff5a6',2)
  paint('M0 0L16 -4L13 0L16 4Z','#ffe0ba')
  paint('M0 0L6 -2V2Z',ink)
  paint('M98 -4.7H108Q114 0 108 4.7H98Z','#ef9e8a',1,ink)
  paint('M96 -4.7H102V4.7H96Z','#cbd4de',1,ink)
  stroke('M97 -2H101','#fff',1.2)
  add('</g>')
  // Bookcloth, foil, linen headband and silk bookmark.
  gradient('cloth',['#a4b3a4','#909f98','#75888a'])
  gradient('fore',['#776469','#dcd5bc','#a39da1','#ebd9c4','#6c6467'],'y')
  oval(1459,895,144,19,'url(#penumbra)',.72)
  paint('M1354 824L1466 823L1563 899L1436 904Q1431 905 1427 900L1352 844Q1343 838 1354 824Z','#5b726c',1,ink,1.4)
  paint('M1435 887L1555 882L1558 896L1436 901Q1428 897 1435 887','url(#fore)',1,ink)
  paint('M1354 824L1465 822L1562 882L1436 887Q1431 888 1430 894L1350 835Q1349 826 1354 824Z','url(#cloth)',1,ink,1.28)
  stroke('M1356 825L1432 887M1364 825L1441 885M1378 829L1463 827L1545 878L1442 881Z','#ffebbc',1,.95)
  stroke('M1361 824L1439 885M1370 826L1442 882','#385254',.83)
  paint('M1526 885L1536 885C1545 891 1538 911 1564 919L1550 917L1549 922Q1531 911 1531 894Z','#619e9b',1,ink,1.22)
  stroke('M1534 887Q1536 911 1555 918','#edcea7',.82)
  add('<g transform="matrix(1 0 1.27 .83 1456 853)" stroke="#ffe3ab" fill="none">')
  for(const r of [15,23])add('<circle r="'+r+'" stroke-width=".8"/>')
  add('<ellipse rx="34" ry="10" transform="rotate(-24)" stroke-width=".93"/>')
  paint('M0 -14Q1 -1 10 0Q1 1 0 14Q-1 1 -10 0Q-1 -1 0 -14','#fff0c6')
  for(let i=0;i<16;i++)oval(23*Math.cos(i*Math.PI/8),23*Math.sin(i*Math.PI/8),i%4?.8:2,i%4?.8:2,'#fff5ce')
  add('</g>')
  save('paper')
}
function garden(){
  gradient('bloom',['#dff3ff','#a5b6ee','#7279bc'],'y')
  gradient('petal',['#fff6d7','#7a9cd3','#55518d'],'y')
  for(const [x,y,n,r] of [[585,454,26,18],[619,469,23,17],[355,870,9,11]]){
    if(n===9){
      stroke('M310 890Q342 875 379 864M335 882L348 859','#494528',4)
      stroke('M311 889L378 863','#a7ad51',2)
      paint('M349 875Q368 876 370 889Q354 888 349 875','#637f53',1,ink)
    }
    for(let j=n-1;j>=0;j--){
      const u=Math.sqrt(j/n),a=j*2.4,f=3.7+random()*3.2
      add('<g transform="translate('+(x+Math.cos(a)*u*r*1.23)+' '+(y+Math.sin(a)*u*r*.97)+') rotate('+(a*65)+') scale('+f/6+')">')
      paint('M0 -1C-9 -10 -10 2 -2 1C-10 7 -1 10 0 2C7 10 10 2 2 0C10 -6 0 -10 0 -1Z',j%3?'url(#bloom)':'url(#petal)',.96,'#504d85',.74)
      stroke('M-4 -2L3 4M-3 4L4 -4','#fbfbff',.62,.8)
      oval(0,0,1.5,1.4,'#ffdb79')
      add('</g>')
    }
  }
  stroke('M580 498Q601 503 620 497M585 490Q580 510 597 514','#fffde0',1.18,.94)
  save('flowers')
  for(const d of ['M13 5L13 546','M123 57L123 534','M132 62L132 534','M264 238V520','M303 136V514','M0 128L307 243','M0 562L319 522']){
    stroke(d,'#475577',2,.65)
    stroke(d,'#fff6dc',.87,.98)
  }
  save('sash')
}
module.exports=()=>{
  fs.mkdirSync(folder,{recursive:true})
  seed=603
  interior();board();desks();paper();garden()
  return layers
}
if(require.main===module)module.exports()
