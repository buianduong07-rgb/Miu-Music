const {chromium}=require("playwright");
(async()=>{
const b=await chromium.launch({channel:"msedge"})
const p=await b.newPage()
await p.goto(require('url').pathToFileURL(require('path').resolve("index.html")).href)
let data=await p.evaluate(()=>all.map(t=>{
let c=document.createElement('canvas');c.width=304;c.height=80
let g=c.getContext('2d');art(t,c);g.filter=c.style.filter;g.drawImage(t.image,0,0,80,80)
g.filter='none';g.fillStyle='#211f2d';g.fillRect(80,0,224,80)
g.font='bold 12px Segoe UI';g.fillStyle='#c2a5ff';g.fillText('MIU MUSIC   /   '+(t.live?'RADIO':'MP3'),92,15)
g.font='bold 17px Segoe UI';g.fillStyle='white';g.fillText(t.title,92,44,210)
g.font='15px Segoe UI';g.fillStyle='#cdc6db';g.fillText(t.artist,92,70)
let d=g.getImageData(0,0,304,80).data,a=[]
for(let i=0;i<d.length;i+=4)a.push(((d[i]>>3)<<11)|((d[i+1]>>2)<<5)|(d[i+2]>>3))
return '{'+a.join(',')+'}'
}))
require("fs").writeFileSync('firmware/covers.inc','static const uint16_t pixels[5][24320]={\n'+data.join(',\n')+'};')
await b.close()})()

