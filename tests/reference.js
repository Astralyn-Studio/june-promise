const {remaining}=require('../upstream/render-engine/layout')
const d0=Date.parse('2027-01-01T16:00:00Z')
let lines=[]
for(let i=-500;i<1100;i++)for(let ds of [-1,0,1,128,360])for(let offset of [-1,0,1]){
 let stamp=d0+i*86400000
 let target=new Date(stamp+ds*86400000+8*3600000).toISOString().slice(0,10)
 let t=stamp+offset*1000
 lines.push([target.replaceAll('-',''),t/1000,remaining(target,new Date(t))].join(' '))
}
console.log(lines.join('\n'))
