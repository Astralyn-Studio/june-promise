const {remaining,layout}=require('../render-engine/layout.js')
const assert=require('assert').strict
for(let z of ['America/New_York','Asia/Shanghai','Europe/Berlin']){
 process.env.TZ=z
 for(const [a,b,c] of [['2028-02-11','2028-06-18',128],['2028-02-12','2028-06-18',127],['2028-02-28','2028-03-01',2],['2027-12-31','2028-01-01',1],['2027-03-13','2027-03-15',2],['2027-11-06','2027-11-08',2],['2027-06-18','2027-06-18',0],['2027-06-22','2027-06-18',0],['2027-06-18','',null]]){
 assert.equal(remaining(b,new Date(a+'T23:59:59'),z),c)
 }
 console.log(z,'9 calendar tests passed')
}
for(let n=0;n<=999;n++){
 for (const k of [-1,1]){
 let r=layout(n,1.035,22*k,6*k)
 for(const [i,x,y,w] of r){
 assert(x>=436&&y>=236&&y+w<506&&x+w<1318)
 }
 }
}
console.log('1000 settings verified inside board')
for(const zone of ['Pacific/Honolulu','Asia/Tokyo','America/New_York']){
 process.env.TZ=zone
 const tests=[
 ['2028-03-01','2028-02-28T15:59:59.999Z',2],
 ['2028-03-01','2028-02-28T16:00:00Z',1],
 ['2028-03-01','2028-02-29T16:00:00Z',0],
 ['2028-03-01','2028-03-05T16:00:00Z',0],
 ['2028-06-18','2028-02-10T16:00:00Z',128],
 ['2028-06-19','2028-02-10T16:00:00Z',129],
 ['2028-06-18','2028-02-11T16:00:00Z',127],
 ['2028-06-18','2028-02-16T16:00:00Z',122],
 ['2028-06-18','2028-02-09T16:00:00Z',129],
 ['2027-02-29','2027-02-28T16:00:00Z',null],
 ['2028-01-01','2027-12-31T15:59:59Z',1],
 ['2028-01-01','2027-12-31T16:00:00Z',0],
 ['2028-01-01','2027-12-31T16:00:00Z',1,'America/Los_Angeles'],
 ['2028-01-01','2027-12-31T16:00:00Z',null,'Bogus/City'],
 ['2028-01-01','invalid',null]]
 for(const [d,t,n,z] of tests)assert.equal(remaining(d,new Date(t),z),n)
 console.log(zone,tests.length,'additional cases passed')
}
