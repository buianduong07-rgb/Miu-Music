'use strict'
const fs=require('node:fs'),path=require('node:path'),http=require('node:http'),crypto=require('node:crypto')
const root=path.dirname(__dirname),dir=path.join(__dirname,'library'),db=path.join(dir,'songs.json')
fs.mkdirSync(dir,{recursive:true})
const songs=fs.existsSync(db)?JSON.parse(fs.readFileSync(db,'utf8')):[]
const file=id=>path.join(dir,id+'.mp3')
const max=48*1024*1024
const origin='http://127.0.0.1:18473'
const files=new Map(['/music/binh-an.mp3','/music/neu-em.mp3'].map(u=>[u,path.join(root,u.slice(1))]))
function mp3(data){
 // Remove embedded pictures and find two consecutive Layer III frames.
 let i=0
 if(data.toString('ascii',0,3)==='ID3')i=10+data.subarray(6,10).reduce((a,b)=>128*a+(b&127),0)
 const stop=Math.min(i+8192,data.length-4)
 for(;i<stop;i++){
  if(data[i]!==255||(data[i+1]&230)!==226)continue
  const v=data[i+1]>>3&3,rate=[44100,48000,32000][data[i+2]>>2&3]
  const kb=(v===3?[0,32,40,48,56,64,80,96,112,128,160,192,224,256,320]:[0,8,16,24,32,40,48,56,64,80,96,112,128,144,160])[data[i+2]>>4]
  if(!rate||!kb||v===1)continue
  const j=i+Math.floor((v===0?288000:144000)*kb/rate)+(data[i+2]>>1&1)
  if(data[j]===255&&(data[j+1]&254)===(data[i+1]&254))return data.subarray(i)
 }
 throw Error('Không nhận được âm thanh MP3 hợp lệ.')
}
function add(title,data){
 const audio=mp3(data),id=crypto.createHash('sha256').update(audio).digest('hex')
 let t=songs.find(t=>t.id===id)
 if(t)return t
 if(songs.length>=60)throw Error('Thư viện Wi-Fi đã đủ 60 bài.')
 t={id,title:title.replace(/\.mp3$/i,'').trim().slice(0,120)||'Nhạc Wi-Fi',artist:'Thư viện Wi-Fi',url:'/audio/'+id+'.mp3'}
 fs.writeFileSync(file(id),audio)
 fs.writeFileSync(db+'.tmp',JSON.stringify([...songs,t],null,2))
 fs.renameSync(db+'.tmp',db)
 songs.push(t);link.discover()
 return t
}
function serve(req,res,name){
 const size=fs.statSync(name).size
 const range=/^bytes=(\d+)-(\d*)$/.exec(req.headers.range||'')
 const start=range?Number(range[1]):0,end=range?.[2]?Math.min(size-1,Number(range[2])):size-1
 if(start>end)return res.writeHead(416).end()
 if(range)res.setHeader('Content-Range','bytes '+start+'-'+end+'/'+size)
 res.writeHead(range?206:200,{'Content-Type':'audio/mpeg','Accept-Ranges':'bytes','Content-Length':end-start+1})
 const stream=fs.createReadStream(name,{start,end})
 res.on('close',()=>stream.destroy())
 stream.on('error',()=>res.destroy()).pipe(res)
}
let link
const server=http.createServer(async(req,res)=>{
 res.setHeader('Cache-Control','no-store')
 res.setHeader('X-Content-Type-Options','nosniff')
 res.setHeader('Cross-Origin-Resource-Policy','same-origin')
 if(req.headers.host!=='127.0.0.1:18473'||(req.headers.origin&&req.headers.origin!==origin))return res.writeHead(403).end()
 const json=(v,status=200)=>res.writeHead(status,{'Content-Type':'application/json; charset=utf-8'}).end(JSON.stringify(v))
 try{
  const u=new URL(req.url,origin)
  if(req.method==='POST'&&u.pathname==='/api/add'){
   if(req.headers.origin!==origin||req.headers['x-miu']!=='upload')return res.writeHead(403).end()
   if(!(Number(req.headers['content-length'])<=max))return json({error:'Tệp vượt quá 48 MB.'},413)
   let chunks=[]
   for await(const b of req)chunks.push(b)
   return json(add(u.searchParams.get('name')||'',Buffer.concat(chunks)))
  }
  if(!['GET','HEAD'].includes(req.method))return res.writeHead(405).end()
  if(u.pathname==='/'||u.pathname==='/index.html')return res.writeHead(200,{'Content-Type':'text/html; charset=utf-8'}).end(fs.readFileSync(path.join(root,'index.html')))
  if(u.pathname==='/api/library')return json({...link.status(),songs})
  if(files.has(u.pathname))return serve(req,res,files.get(u.pathname))
  const t=songs.find(t=>t.url===u.pathname)
  if(t)return serve(req,res,file(t.id))
  res.writeHead(404).end()
 }catch(e){if(!res.headersSent)json({error:e.code?'Không thể đọc hoặc lưu tệp.':e.message},400)}
})
server.on('error',e=>{console.error(e.code);process.exit(1)})
server.listen(18473,'127.0.0.1',()=>{link=require('./link.cjs').connect(songs,file);console.log(origin)})
