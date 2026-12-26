// Plate stays in its source resolution. Evaluate the chalk atlas again directly on the UHD canvas.
const fs=require('fs'),{layout}=require('./layout')
const a=fs.readFileSync('cache/type.rgba'),out=fs.readFileSync('cache/uhd.rgb')
const sx=3840/1672,sy=2160/941
for(const [i,x,y,w] of layout(128)){
 for(let Y=Math.floor(sy*y);Y<sy*(y+w);Y++)for(let X=Math.floor(sx*x);X<sx*(x+w);X++){
  let f=0
  for(let u=.125;u<1;u+=.25)for(let v=.125;v<1;v+=.25){
    let s=Math.floor(((X+u)/sx-x)*384/w),t=Math.floor(((Y+v)/sy-y)*384/w)
    if(s>=0&&s<384&&t>=0&&t<384)f+=a[((i%4*384+s)+(Math.floor(i/4)*384+t)*1536)*4+3]/4080
  }
  let j=(X+3840*Y)*3, sun=Math.max(0,Math.min(1,(out[j]-28)/150))
  for(let [k,c] of [245+10*sun,240+7*sun,239-29*sun].entries())out[j+k]=Math.round(out[j+k]*(1-f)+c*f)
 }
}
fs.writeFileSync('cache/uhd-type.rgb',out)
