const fs=require('fs'),crypto=require('crypto'),path=require('path'),cp=require('child_process')
const folder=path.resolve(__dirname,'../wifi/compressed')
const bundledFfmpeg=path.join(__dirname,'ffmpeg.exe')
const ffmpeg=process.env.MIU_FFMPEG||(fs.existsSync(bundledFfmpeg)?bundledFfmpeg:'ffmpeg')
fs.mkdirSync(folder,{recursive:true})
const hash=b=>crypto.createHash('sha256').update(b).digest()
function compress(file){
 const id=hash(fs.readFileSync(file)).toString('hex')
 const dest=path.join(folder,id+'.mp3')
 if(!fs.existsSync(dest)){
  const temp=dest+'.tmp'
  cp.execFileSync(ffmpeg,['-nostdin','-loglevel','error','-y','-protocol_whitelist','file','-f','mp3','-i',file,'-map','0:a:0','-map_metadata','-1','-ac','1','-ar','24000','-c:a','libmp3lame','-b:a','32k','-write_xing','0','-id3v2_version','0','-f','mp3',temp],{windowsHide:true,timeout:120000})
  fs.renameSync(temp,dest)
 }
 const data=fs.readFileSync(dest)
 if(!data.length||data.length%96)throw Error('MP3 size')
 for(let i=0;i<data.length;i+=96)if(data[i]!==255||data[i+1]!==243||data[i+2]!==68)throw Error('MP3 frame '+i+' '+data.subarray(i,i+4).toString('hex'))
 return {id,data,dest,hash:hash(data)}
}
module.exports={compress}
if(require.main===module){
 const songs=require('../wifi/library/songs.json')
 const [a,b]=['music/neu-em.mp3','music/binh-an.mp3'].map(compress)
 if(songs[0].id!==b.id)throw Error('Library changed')
 const result=Buffer.alloc(0x600000,255)
 a.data.copy(result);b.data.copy(result,a.data.length)
 let offset=Math.ceil((a.data.length+b.data.length)/4096)*4096
 const ids=[a,b].map(t=>t.hash.toString('hex'))
 fs.writeFileSync('offline/size.h','#pragma once\n#define FIRST_SIZE '+a.data.length+'\n#define SECOND_SIZE '+b.data.length+'\n#define STORE_START '+offset+'\n#define BUILTIN_HASHES '+JSON.stringify(ids[0])+','+JSON.stringify(ids[1])+'\n')
 console.log(a.data.length,b.data.length,offset)
 for(const [i,t] of songs.entries()){
  let c=compress('wifi/library/'+t.id+'.mp3')
  if(ids.includes(c.hash.toString('hex')))continue
  const next=offset+4096+Math.ceil(c.data.length/4096)*4096
  if(next>result.length)continue
  let h=Buffer.alloc(92)
  h.write('MIU3');h.writeUInt32LE(i+1,4);h.writeUInt32LE(c.data.length,8);c.hash.copy(h,12);require('../wifi/link.cjs').manifest([t]).copy(h,44,1)
  h.copy(result,offset);c.data.copy(result,offset+4096)
  offset=next
  console.log(i+1,c.data.length,offset)
 }
 fs.writeFileSync('offline/flash.bin',result)
 console.log('free seconds',(result.length-offset-4096)/4000)
}
