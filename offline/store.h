#pragma once
#include "size.h"
#include "esp_partition.h"
#include "mbedtls/sha256.h"
namespace miu {
struct Record {
 uint32_t magic,id,size;
 uint8_t hash[32];
 char title[48];
};
static_assert(sizeof(Record)==92);
constexpr uint32_t MAGIC=0x3355494d;
struct Entry {char title[48];uint32_t size;uint8_t hash[32];};
static_assert(sizeof(Entry)==84);
static const esp_partition_t* store=nullptr;
static uint32_t tail=STORE_START;
static const uint8_t* flash=nullptr;
static uint32_t offlinePos[60]{};
static std::atomic<uint32_t> sizes[60]{};

static uint8_t hashes[60][32]{};
static uint32_t rounded(uint32_t n){return (n+4095u)&~4095u;}
static void publish(int i,uint32_t pos,uint32_t bytes,const uint8_t* hash){
 offlinePos[i]=pos;
 memcpy(hashes[i],hash,32);
 sizes[i].store(bytes);
}
const uint8_t* cachedAudio(int id,size_t* bytes){
 if(id<1||id>60||!flash)return nullptr;
 *bytes=sizes[id-1].load();
 return *bytes?flash+offlinePos[id-1]:nullptr;
}
static bool saved(int i){return i>=0 && i<60 && sizes[i].load()!=0;}
static bool readyForWrite();
static void startStore(const uint8_t* data){
 store=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_ANY,"song");
 if(!store||!data||store->size!=0x600000){store=nullptr;return;}
 flash=data;
 uint8_t digest[32];
 mbedtls_sha256(data+FIRST_SIZE,SECOND_SIZE,digest,0);
 publish(0,FIRST_SIZE,SECOND_SIZE,digest);
 strcpy(library.title[0],"Mot Nam Moi Binh An");library.count=1;
 while(tail+4096<=store->size){
  Record r;memcpy(&r,data+tail,sizeof(r));
  if(r.magic!=MAGIC||!r.id||r.id>60||!r.size||r.size%96||r.size>store->size-tail-4096)break;
  if(mbedtls_sha256(data+tail+4096,r.size,digest,0)||memcmp(r.hash,digest,32))break;
  publish(r.id-1,tail+4096,r.size,r.hash);
  memcpy(library.title[r.id-1],r.title,48);library.title[r.id-1][47]=0;
  library.count=std::max(library.count,(uint8_t)r.id);
  tail+=4096+rounded(r.size);
 }
 ESP_LOGI("MiuStore","Offline slots %u, remaining %u",library.count,(unsigned)(store->size-tail));
}
// Verify each payload against its authenticated manifest. Write the header last,
// so loss of power leaves the previous records readable.
static bool receiveSong(int fd,int i,const Entry& e){
 if(!store||saved(i)||!e.size||e.size%96||tail+4096>=store->size||e.size>store->size-tail-4096)return false;
 Record r{MAGIC,(uint32_t)i+1,e.size,{},{}};
 memcpy(r.hash,e.hash,32);memcpy(r.title,e.title,47);
 auto buf=std::make_unique<uint8_t[]>(4096);
 if(esp_partition_erase_range(store,tail,4096)!=ESP_OK)return false;
 for(uint32_t j=0;j<e.size;j+=4096){
  uint32_t n=std::min<uint32_t>(4096u,e.size-j);
  if(!readExact(fd,buf.get(),n))return false;
  if(j==0&&(buf[0]!=255||buf[1]!=243||buf[2]!=68))return false;
  if(esp_partition_erase_range(store,tail+4096+j,4096)!=ESP_OK||
    esp_partition_write(store,tail+4096+j,buf.get(),n)!=ESP_OK)return false;
  vTaskDelay(1);
 }
 uint8_t digest[32];
 if(mbedtls_sha256(flash+tail+4096,e.size,digest,0)||memcmp(digest,e.hash,32))return false;
 if(esp_partition_write(store,tail,&r,sizeof(r))!=ESP_OK)return false;
 publish(i,tail+4096,e.size,e.hash);tail+=4096+rounded(e.size);
 ESP_LOGI("MiuStore","Saved Web %d, verified %u bytes",i+1,(unsigned)e.size);
 Application::GetInstance().Schedule([](){catalogChanged();});
 return true;
}
}

