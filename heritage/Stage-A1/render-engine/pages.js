const fs=require('fs')
for(const embed of [0,1]){
 let html=fs.readFileSync('render-engine/watch.html','utf8').replace('__LAYOUT__',fs.readFileSync('render-engine/layout.js','utf8'))
 for(const [tag,path] of Object.entries({ATLAS:'chalk.png',BASE:'base.mp4',STILL:'still.jpg',CLEAN:'clean.jpg',COMPARE:'Compare.mp4'})){
  const mime=path.endsWith('mp4')?'video/mp4':path.endsWith('.jpg')?'image/jpeg':'image/png'
  html=html.replaceAll('__'+tag+'__',embed?'data:'+mime+';base64,'+fs.readFileSync('mobile-preview/'+path).toString('base64'):path)
 }
 html=html.replace('__LINKS__',embed?'离线试映':'<a href="June-Promise-720p.mp4">720P</a>　<a href="June-Promise-1080p.mp4">1080P</a>　<a href="Day-change.mp4">换日特写</a>　<a href="Compare.mp4">新旧对照</a>　<a href="June-Promise.html" download>离线版</a>')
 fs.writeFileSync('mobile-preview/'+(embed?'June-Promise':'index')+'.html',html)
}
