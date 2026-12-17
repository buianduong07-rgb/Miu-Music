#pragma once
#include "lwip/sockets.h"
#include "mbedtls/md.h"
#include "esp_timer.h"
#include <memory>
#include <atomic>
#include <cstring>
#include <string>
namespace miu {
#include "../wifi/key.h"
// Only the app thread touches the catalog or draws. The source task receives
// an authenticated socket from the listener when a song is requested.
struct Catalog { uint8_t count; char title[60][48]; };
static Catalog library{};
static std::atomic<uint32_t> lastContact{0};
static bool connected(){uint32_t t=lastContact.load();return t && (uint32_t)(esp_timer_get_time()/1000)-t<8000;}
static void refresh(bool);
static void catalogChanged();
extern std::atomic<int> wanted;
extern std::atomic<int> audioFd;
static bool readExact(int fd,void* data,int n){
 auto b=(uint8_t*)data;
 while(n){int r=recv(fd,b,n,0);if(r<=0)return false;b+=r;n-=r;}
 return true;
}
}
#include "store.h"
namespace miu {
static bool sign(const uint8_t* data,size_t n,uint8_t* out){
 return mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
 (const uint8_t*)syncKey,64,data,n,out)==0;
}
static bool exchangeList(int fd,uint8_t* buf,Catalog* previous,bool& first){
 timeval limit{2,0};
 setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&limit,sizeof(limit));
 setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&limit,sizeof(limit));
 if(!readExact(fd,buf,16))return false;
 esp_fill_random(buf+16,16);
 if(!sign(buf,32,buf+32)||send(fd,buf+16,48,0)!=48)return false;
 if(!readExact(fd,buf+32,1)||buf[32]<128||buf[32]>188)return false;
 const uint8_t count=buf[32]-128;
 int n=count*sizeof(Entry);
 uint8_t expected[32],received[32];
 if(!readExact(fd,buf+33,n)||!readExact(fd,received,32)||!sign(buf,33+n,expected))return false;
 unsigned diff=0;
 for(int i=0;i<32;++i)diff|=expected[i]^received[i];
 if(diff)return false;
 lastContact=(uint32_t)(esp_timer_get_time()/1000);
 auto current=std::make_shared<Catalog>();current->count=count;
 uint8_t ack[66]={count,0};
 uint32_t freeBytes=store?store->size-tail:0;
 memcpy(ack+2,&freeBytes,4);
 int request=wanted.load();
 if(request>0&&request<=count)ack[1]=request;
 Entry candidate{};
 static uint32_t retry=0;
 for(int i=0;i<count;++i){
  Entry e{};memcpy(&e,buf+33+i*sizeof(Entry),sizeof(e));
  memcpy(current->title[i],e.title,47);current->title[i][47]=0;
  if(saved(i)){
   if(memcmp(hashes[i],e.hash,32))return false;
   ack[6+i]=1;
  }else if(!e.size||e.size%96||freeBytes<4096||e.size>freeBytes-4096){
   ack[6+i]=2;
  }else if(!ack[1] && readyForWrite() && (!retry||lastContact.load()-retry>30000)){
   ack[1]=128+i+1;candidate=e;
  }
 }
 if(first||memcmp(previous,current.get(),sizeof(Catalog))!=0){
  *previous=*current;first=false;
  Application::GetInstance().Schedule([current](){
   library=*current;
   ESP_LOGI("MiuSync","Catalog ready: %d",library.count);
   catalogChanged();
  });
 }
 if(send(fd,ack,sizeof(ack),0)!=sizeof(ack)||!ack[1])return false;
 if(ack[1]>128){
  retry=lastContact.load();
  if(receiveSong(fd,ack[1]-129,candidate))retry=0;
  return false;
 }
 // Transfer ownership exactly once. The source cancels pending requests on stop.
 if(!wanted.compare_exchange_strong(request,-1))return false;
 audioFd.store(fd);
 return true;
}
static void listenWeb(void*){
 auto buf=std::make_unique<uint8_t[]>(33+60*sizeof(Entry));
 auto prev=std::make_unique<Catalog>();bool first=true;
 sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_port=htons(18474);addr.sin_addr.s_addr=INADDR_ANY;
 for(;;){
 vTaskDelay(pdMS_TO_TICKS(1200));
 if(!WifiStation::GetInstance().IsConnected())continue;
 int server=socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);
 int udp=socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
 int one=1;
 if(server>=0)setsockopt(server,SOL_SOCKET,SO_REUSEADDR,&one,sizeof(one));
 if(server>=0 && udp>=0 && bind(server,(sockaddr*)&addr,sizeof(addr))==0 &&
 listen(server,2)==0 && bind(udp,(sockaddr*)&addr,sizeof(addr))==0){
 ESP_LOGI("MiuSync","Listening on 18474");
 while(WifiStation::GetInstance().IsConnected()){
 fd_set reads;FD_ZERO(&reads);FD_SET(udp,&reads);FD_SET(server,&reads);
 timeval tv{2,0};
 if(select(std::max(server,udp)+1,&reads,nullptr,nullptr,&tv)<0)break;
 if(FD_ISSET(udp,&reads)){
 char query[24];sockaddr_in peer{};socklen_t size=sizeof(peer);
 int got=recvfrom(udp,query,sizeof(query),0,(sockaddr*)&peer,&size);
 if(got==8&&!memcmp(query,"MIUFIND1",8))sendto(udp,"MIUHERE1",8,0,(sockaddr*)&peer,size);
 }
 if(FD_ISSET(server,&reads)){
 int fd=accept(server,nullptr,nullptr);
 if(fd>=0&&!exchangeList(fd,buf.get(),prev.get(),first))close(fd);
 }
 }
 }
 if(server>=0)close(server);
 if(udp>=0)close(udp);
 }
}
}

