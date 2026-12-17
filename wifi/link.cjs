'use strict'
const net=require('node:net'), dgram=require('node:dgram'), os=require('node:os')
const fs=require('node:fs'),crypto=require('node:crypto'),path=require('node:path')
const key=fs.readFileSync(path.join(__dirname,'key.h'),'utf8').match(/"([0-9a-f]{64})"/)[1]
const sign=b=>crypto.createHmac('sha256',key).update(b).digest()
const port=18474
const {compress}=require('../offline/encode.cjs')
const cacheMP3=new Map()
function entry(t){
 if(!cacheMP3.has(t.id)){
  try{
   const {data,hash,dest}=compress(path.join(__dirname,'library',t.id+'.mp3'))
   cacheMP3.set(t.id,{size:data.length,hash,dest})
  }catch(e){console.error('Cannot compress',t.id);return {size:0,hash:Buffer.alloc(32)}}
 }
 return cacheMP3.get(t.id)
}
function manifest(songs, format=2){
 const width=format===2?84:48
 const b=Buffer.alloc(1+width*songs.length)
 b[0]=(format===2?128:0)+songs.length
 songs.forEach(({title},i)=>{
  const short=title.normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/đ/g,'d').replace(/Đ/g,'D').replace(/[^ -~]/g,'').trim()
  b.write(short||'MP3 '+(i+1),1+i*width,47,'ascii')
  if(format===1)return
  const info=entry(songs[i])
  b.writeUInt32LE(info.size,49+i*84)
  info.hash.copy(b,53+i*84)
 })
 return b
}
function connect(songs,filename){
 const cache=path.join(__dirname,'host.txt')
 let offline=[],freeBytes=null,saving=null,host='',last=0,confirmed=0,active=0,busy=false,format=2
 const valid=ip=>net.isIPv4(ip)&&/^(10\.|192\.168\.|172\.(1[6-9]|2\d|3[01])\.)/.test(ip)
 if(fs.existsSync(cache)){const ip=fs.readFileSync(cache,'utf8').trim();if(valid(ip))host=ip}
 function poll(ip){
  if(busy||!valid(ip))return
  busy=true
  const wireFormat=format
  const snapshot=songs.slice()
  const payload=manifest(snapshot,wireFormat)
  const s=net.connect(port,ip)
  const nonce=crypto.randomBytes(16)
  let reply=Buffer.alloc(0),state=0,body,stream
  s.setTimeout(3200,()=>s.destroy())
  s.on('connect',()=>s.write(nonce))
  s.on('error',()=>s.destroy())
  s.on('close',()=>{
   if(state<2){
    busy=false
    if(state===1)format=wireFormat===2?1:2
    if(Date.now()-last>7000)host=''
   }
   if(stream){stream.destroy();if(active===stream)active=0}
  })
  s.on('data',data=>{
   if(state>=2)return s.destroy()
   reply=Buffer.concat([reply,data])
   if(state===0&&reply.length>=48){
    const challenge=Buffer.concat([nonce,reply.subarray(0,16)])
    if(reply.length!==48||!crypto.timingSafeEqual(sign(challenge),reply.subarray(16,48)))return s.destroy()
    body=payload
    reply=Buffer.alloc(0);state=1
    s.write(Buffer.concat([body,sign(Buffer.concat([challenge,body]))]))
   }else if(state===1&&reply.length>=(wireFormat===2?66:2)){
    const index=reply[1]&127,save=wireFormat===2&&reply[1]>128
    if(reply[0]!==snapshot.length||index>reply[0])return s.destroy()
    offline=wireFormat===2?Array.from(reply.subarray(6,6+reply[0])):[]
    freeBytes=wireFormat===2?reply.readUInt32LE(2):null
    if(!last||confirmed!==reply[0])console.log('Miu acknowledged',reply[0])
    last=Date.now();confirmed=reply[0];state=2;busy=false
    if(host!==ip){host=ip;fs.writeFileSync(cache,ip)}
    if(!reply[1])return s.end()
    s.setTimeout(0)
    const song=snapshot[index-1]
    if(save){
     busy=true;saving=song.id
     s.setTimeout(60000,()=>s.destroy())
     s.once('close',()=>{busy=false;saving=null})
     const file=entry(song).dest
     if(!file)return s.destroy()
     const input=fs.createReadStream(file)
     s.on('close',()=>input.destroy())
     input.on('error',()=>s.destroy());input.pipe(s)
     console.log('Saving offline',index)
     return
    }
    stream=fs.createReadStream(filename(song.id));active=stream
    stream.song=song.id
    stream.on('error',()=>s.destroy())
    stream.pipe(s)
    console.log('Sending track',reply[1])
   }
  })
 }
 const udp=dgram.createSocket('udp4')
 udp.on('error',e=>console.warn('Discovery',e.code))
 udp.on('message',(data,peer)=>{
  if(!host&&peer.port===port&&data.toString()==='MIUHERE1')poll(peer.address)
 })
 function discover(){
  if(busy)return
  if(host)return poll(host)
  const targets=new Set(['255.255.255.255'])
  for(const n of Object.values(os.networkInterfaces()).flat())if(!n.internal&&valid(n.address)){
   const mask=n.netmask.split('.')
   targets.add(n.address.split('.').map((x,i)=>Number(x)|(255-Number(mask[i]))).join('.'))
  }
  for(const ip of targets)udp.send('MIUFIND1',port,ip)
 }
 udp.bind(0,'0.0.0.0',()=>{udp.setBroadcast(true);discover();setInterval(discover,1500)})
 return {discover,status:()=>({online:!!saving||Date.now()-last<7000,offline,freeBytes,saving,confirmed,streaming:active?.song||null})}
}
module.exports={connect,manifest}
