function layout(days=128,scale=1,dx=0,dy=0){
 const out=[]
 function place(i,x,y,w){
   const q=w*384/360*scale
   out.push([i,878+dx+(x-878)*scale-q/32,354+dy+(y-354)*scale-q/32,q])
 }
 for(let i=0;i<5;i++)place(i,878-2*102-34+i*102,250+[1,0,-1,1,-1][i],68)
 let number=String(days),widths=[...number].map(n=>n==='1'?71:96)
 let x=890-(widths.reduce((a,b)=>a+b,0)+73)/2
 for(let [i,d] of [...number].entries()){place(+d+6,x,324+[1,-1,0,1,0,1][i%6],135);x+=widths[i]}
 place(5,x+5,387,70)
 return out
}
function remaining(exam,now=new Date(),zone="Asia/Shanghai"){
 if(!exam)return null
 const [y,m,d]=exam.split('-').map(Number)
 const serial=Date.UTC(y,m-1,d)
 if(!Number.isFinite(serial)||new Date(serial).toISOString().slice(0,10)!==exam)return null
 let local
 try{
  const parts=Object.fromEntries(new Intl.DateTimeFormat("en-CA",{year:"numeric",month:"numeric",day:"numeric",timeZone:zone}).formatToParts(now).map(({type,value})=>[type,+value]))
  local=Date.UTC(parts.year,parts.month-1,parts.day)
 }catch{return null}
 return Math.max(0,Math.round((serial-local)/86400000))
}
if(typeof module!=='undefined')module.exports={layout,remaining}
