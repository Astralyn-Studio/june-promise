// Composite straight alpha before downsampling. Keep occluding silhouettes on
// their original side of the desktop edge, including books and seat backs.
const sharp=require('sharp')
const clamp=x=>Math.min(1,Math.max(0,x))
module.exports=async function paint(plate){
  const layers=require('./illustration.cjs')()
  for(const [name,svg] of Object.entries(layers)){
    const layer=await sharp(svg).ensureAlpha().raw().toBuffer()
    for(let i=0;i<3840*2160;i++){
      let a=layer[4*i+3]/255
      if(!a)continue
      if(name==='maple'){
        const r=plate[i*3],g=plate[i*3+1],b=plate[i*3+2]
        a*=.71*clamp((r-b-35)/40)*clamp((g-103)/42)*clamp((g-b-12)/22)
      }
      layer[4*i+3]=Math.round(255*a)
      for(let c=0;c<3;c++)plate[i*3+c]=Math.round(plate[i*3+c]*(1-a)+layer[i*4+c]*a)
    }
    if(process.env.EXPORT_LAYERS)await sharp(layer,{raw:{width:3840,height:2160,channels:4}}).png().toFile('build/p54/'+name+'.png')
  }
}
