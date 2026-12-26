// Vector chalk studies carried over from June Promise v0.1.2. The pigment is generated once per glyph.
const fs=require('fs')
const strokes=[
'11 16 13 45/12 17 39 14 36 42/14 43 37 40/26 43 26 80/26 60 40 56/11 58 10 85/6 87 41 76/51 15 90 11/52 16 51 88 92 85/53 39 85 35 82 61/52 64 84 60',
'12 32 15 67/13 32 51 29 88 26 84 62/16 64 87 60/51 7 51 52 50 94',
'25 24 67 19/46 7 45 39/9 45 50 40 92 36/78 9 61 29 38 49 7 68/44 56 78 50/44 55 38 69 78 65 72 84 65 94 53 88',
'14 12 26 23/7 46 25 40 19 59 23 69 18 79/6 87 21 78 46 83 74 87 95 85/37 20 87 15/68 19 56 39 35 59/61 35 60 73/73 40 92 57',
'9 29 52 24 92 20/51 6 35 36 9 62/34 46 34 92/34 44 78 40 77 87 74 94 63 89/35 59 72 55/35 74 74 71',
'20 22 75 17/9 49 50 44 90 41/50 21 46 52 34 74 9 91/49 48 68 73 89 88',
'30 7 17 10 8 25 5 50 8 76 15 89 29 94 44 88 52 69 54 40 49 20 42 11 30 7',
'10 25 30 9 29 53 28 93',
'5 28 14 14 32 8 47 14 51 27 46 42 26 64 4 92 29 91 55 89',
'6 18 21 9 40 8 49 14 51 24 42 38 24 48 43 47 54 57 55 71 47 85 30 93 13 91 4 83',
'39 92 41 8 22 35 3 65 27 64 57 61',
'52 8 14 11 8 46 24 40 42 41 54 53 53 73 46 86 29 94 14 91 4 82',
'44 9 25 21 12 38 6 63 10 81 20 92 38 93 51 81 54 65 48 50 33 45 20 48 7 61',
'4 12 55 8 31 55 20 93',
'28 48 10 32 9 20 17 10 31 7 46 12 50 22 45 34 28 48 10 62 5 76 13 89 28 94 46 90 54 78 48 63 28 48',
'15 91 35 76 47 55 52 30 47 17 38 8 22 9 8 21 5 38 12 51 25 56 40 52 49 44']
let seed=22142
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
let size=1536,pixels=Buffer.alloc(size*size*4)
function glyph(path,j){
 let dx=j%4*384+12,dy=(j>>2)*384+12
 for(let line of path.split('/')){
 let p=line.split(' ').map(Number),count=p.length/2
 function coord(i,k){return p[Math.min(count-1,Math.max(0,i))*2+k]}
 function pos(i,t,k){
  let a=coord(i-1,k),b=coord(i,k),c=coord(i+1,k),d=coord(i+2,k)
  let w=j<6?.29:.46
  return (1-3*t*t+2*t*t*t)*b+t*t*(3-2*t)*c+w*t*(1-t)*((1-t)*(c-a)-t*(d-b))
 }
 for(let i=0;i<count-1;i++)for(let t=0;t<1;t+=.009){
  let f=(i+t)/(count-1),x=dx+pos(i,t,0)*3.6+Math.sin(f*16)*.74+(50-pos(i,t,1))*(j<6?.12:.24),y=dy+pos(i,t,1)*3.6
  let r=(j<6?16.4:16.9)*(.71+.31*Math.sin(f*Math.PI)+.055*Math.sin(21*f))+(rand()-.5)*1.8
  for(let v=Math.floor(y-r);v<=y+r;v++)for(let u=Math.floor(x-r);u<=x+r;u++){
    let h=(u+size*v)*4
    if((u-x)**2+(v-y)**2<r*r)pixels[h+3]=255
  }
 }
 }
}
strokes.forEach(glyph)
let temp=Buffer.from(pixels)
for(let y=3;y<size-3;y++)for(let x=3;x<size-3;x++){
 let i=(y*size+x)*4,offset=Math.round((rand()-.5)*4)+Math.round((rand()-.5)*4)*size
 if(temp[i+3+4*offset]){
   let a=.921+.088*Math.sin(x*.14+y*.093)*Math.sin(y*.19)+.16*(rand()-.5)
   if(rand()<.087)a*=.29+.71*rand()
   pixels[i]=246;pixels[i+1]=241;pixels[i+2]=238;pixels[i+3]=Math.min(255,Math.round(255*a))
 }else pixels[i+3]=0
}
fs.writeFileSync('cache/type.rgba',pixels)
