// Author all paths in the original camera space. Rasterize strokes and
// synthesize material structure at the target resolution, before lighting.
const fs = require('node:fs')
const sharp = require('sharp')
const width = 3840, height = 2160
const raw = {width, height, channels: 3}
const folder = 'build/master'
let state = 27413
function random() {
  state = (Math.imul(1664525, state) + 1013904223) >>> 0
  return state / 4294967296
}
function linework() {
  const paths = []
  function stroke(path, thickness, opacity, color = '#fff6d4') {
    paths.push('<path d="'+path+'" stroke="'+color+'" stroke-width="'+thickness+'" stroke-opacity="'+opacity+'"/>')
  }
  const dark = '#311e2c'
  // Bevels, routed edges, corners and long grain on each work surface.
  const tops = [
    [167,572,4,927,509,751],[1117,1494,1204,928,1668,751],
    [70,323,-10,750,237,652],[407,647,344,750,613,652],
    [1031,1295,1069,750,1374,652],[1371,1596,1464,750,1720,652],
    [38,222,-48,655,152,594],[309,458,239,672,404,611],
    [525,677,475,672,657,611],[980,1148,1004,672,1202,611],
    [1241,1374,1296,669,1468,608],[1560,1675,1640,675,1730,614]
  ]
  for (const [left,right,front,y,end,start] of tops) {
    const top = start + 64 * (y > 800 ? 1 : .81)
    const bottom = y - 1
    stroke('M'+(front+5)+' '+bottom+' H'+(end-5),.68,.78)
    stroke('M'+(front+5)+' '+(y+3)+' H'+(end-4),.47,.39,dark)
    for (let j=0;j<95;j++) {
      const t=random(), py=top+(bottom-top)*t
      const x=left+(front-left)*t+5
      const xmax=right+(end-right)*t-6
      const length=(xmax-x)*(.03+.33*random())
      const px=x+(xmax-x-length)*random()
      const bend=(random()-.5)*2.1
      stroke('M'+px+' '+py+' q'+length*.32+' '+bend+' '+length+' 0',.22+random()*.36,.08+random()*.16,random()<.58?dark:'#fffce0')
    }
  }
  // Trim, lamp diffusers, glazed beads and thin ruled page edges.
  for (const path of [
    'M435 236 H1318 V504','M427 509 H1330','M427 512 H1332',
    'M688 218 V143 H970','M691 146 H968 V217',
    'M1340 278 H1452 V415','M1533 253 L1671 200',
    'M1567 405 L1641 395 V292','M1544 277 V485',
    'M332 282 V566','M343 346 H408','M340 418 H412',
    'M20 15 V539','M122 64 V531','M133 69 V530','M266 247 V511',
    'M308 157 V515','M4 119 L306 232','M3 131 L306 241','M1 553 L310 520',
    'M412 110 H673','M993 110 H1250','M425 117 H668','M1001 117 H1245',
    'M126 907 Q235 897 265 909 Q286 900 409 908','M441 832 Q450 814 520 832 Q534 836 534 855',
    'M1356 829 L1426 889 Q1430 893 1431 898','M1117 646 H1163',
    'M815 847 L884 819 L852 850','M1264 350 L1304 333 L1288 362'
  ]) stroke(path,.56,.57)
  for(const [x,y,length] of [[1439,891,85],[1161,722,67],[1327,655,70],[1561,726,84],[1115,653,44]]){
    for(let i=0;i<4;i++)stroke('M'+x+' '+(y+i*1.34)+' l'+length+' -1.3',.31,.35,i%2?dark:'#fffcff')
  }
  for (const [x,y] of [[135,621],[230,621],[195,698],[326,698],[375,797],[548,797],[490,692],[604,692],[1061,695],[1196,695],[1189,798],[1349,798],[1544,685],[994,605],[1071,605]]){
    stroke('M'+(x-1.6)+' '+(y+.5)+' a1.75 1.75 0 1 1 3.4 -.4',.49,.76)
    stroke('M'+(x-1)+' '+(y+.7)+' l2 -1.4',.58,.75,dark)
  }
  for(let i=0;i<2700;i++){
    const x=439+874*random(),y=505+6*random()**2
    stroke('M'+x+' '+y+' l'+random()*.94+' -.09',.25+.7*random(),.12+.45*random())
  }
  return Buffer.from('<svg xmlns="http://www.w3.org/2000/svg" width="3840" height="2160" viewBox="0 0 1672 941" preserveAspectRatio="none" fill="none" stroke-linecap="round">'+paths.join('')+'</svg>')
}
function pigment(rgb, layer) {
  const {sin,cos}=Math
  for(let y=0;y<height;y++) {
    for(let x=0;x<width;x++) {
      const i=y*width+x
      const r=rgb[3*i],g=rgb[3*i+1],b=rgb[3*i+2]
      const u=x*1672/width,v=y*941/height
      const tooth=(random()+random()-1)
      let value=tooth*3
      if(v>235 && v<506 && u>435 && u<1320 && g>r+18 && r<80){
        // Faint chalk erasures and flecks in the slate's tooth.
        const stroke=v+.000068*(u-820)**2+2*sin(u*.015)
        value=tooth*6+.83*sin(stroke*4.18)+.8*cos(stroke*1.63)
        if(random()<.003)value+=random()*26
      } else if(r>b+28 && r>115 && g>76){
        const upright=(u>1520&&v<621)||(u>460&&u<675&&v>529&&v<614)||(u>322&&u<430&&v<567)
        const along=upright?y:x,across=upright?x:y
        const warp=across+1.23*sin(.029*along+across*.039)+.86*cos(.011*along+.09*across)
        const ring=warp*.69+.77*sin(warp*.14)+.44*cos(warp*.35)
        value=tooth*5+2.65*sin(ring)+1.48*cos(2.83*ring)+2.9*(sin(3*ring)**7)
      } else if(v>575&&b>g+8&&g>r+3&&r<163){
        value+=1.82*sin(x*1.64+.012*y)
      } else if(g>b+15 && g>r-10){
        value+=1.9*sin(x*.61+y*.89)+tooth*4
      }
      const alpha=layer[i*4+3]/255
      // Grain follows the wood, never crossing into paper or writing.
      const paper=b>155&&v>585&&r-b<22
      for(let c=0;c<3;c++){
        const p=i*3+c
        const ink=layer[i*4+c]
        const weight=v>575 && alpha<.25 && (paper||r-b<32)?0:alpha
        rgb[p]=Math.max(0,Math.min(255,Math.round(rgb[p]+value+(ink-rgb[p])*weight)))
      }
    }
  }
}
module.exports=async function master(write) {
  fs.mkdirSync(folder,{recursive:true})
  const source='art/P4.2a/plates/neutral.png'
  const plate=await sharp(source).resize(width,height,{fit:'fill',kernel:'mks2021'}).removeAlpha().sharpen({sigma:1.15,m1:.52,m2:1.45,x1:3,y2:9,y3:10}).raw().toBuffer()
  const clean=await sharp('pudong/window.png').resize(width,height,{fit:'fill',kernel:'mks2021'}).removeAlpha().raw().toBuffer()
  for(let j=0;j<1322;j++){
    const begin=j*width*3
    clean.copy(plate,begin,begin,begin+882*3)
  }
  const paths=linework()
  fs.writeFileSync(folder+'/linework.svg',paths)
  const layer=await sharp(paths).ensureAlpha().raw().toBuffer()
  pigment(plate,layer)
  const touch=await sharp("p52/touch.svg").ensureAlpha().raw().toBuffer()
  for(let i=0;i<width*height;i++){
    const a=touch[4*i+3]/255
    if(a)for(let c=0;c<3;c++)plate[i*3+c]=Math.round(plate[i*3+c]*(1-a)+touch[i*4+c]*a)
  }
  const image=sharp(plate,{raw})
  await image.clone().png().toFile(folder+'/classroom.png')
  const cloth=await sharp('p52/veil.svg').ensureAlpha().extractChannel(3).raw().toBuffer()
  write(require('node:zlib').zstdCompressSync(cloth))
  for(const w of [1920,2560,3840]){
    const h=w*9/16
    const art=await image.clone().resize(w,h).raw().toBuffer()
    const under=await sharp(source).resize(w,h,{fit:'fill',kernel:'linear'}).removeAlpha().raw().toBuffer()
    const cleanUnder=await sharp('pudong/window.png').resize(w,h,{fit:'fill',kernel:'linear'}).removeAlpha().raw().toBuffer()
    for(let j=0;j<Math.round(h*1322/height);j++){
      const begin=j*w*3
      cleanUnder.copy(under,begin,begin,begin+Math.round(w*882/width)*3)
    }
    const relief=Buffer.alloc(w*h)
    for(let i=0;i<relief.length;i++){
      const j=i*3
      const delta=(art[j]-under[j]+2*(art[j+1]-under[j+1])+art[j+2]-under[j+2])/4
      relief[i]=Math.min(223,Math.max(33,128+Math.round(delta)))
    }
    write(require('node:zlib').zstdCompressSync(relief))
    if(w===3840)await sharp(relief,{raw:{width,height,channels:1}}).png().toFile(folder+'/detail.png')
  }
}
