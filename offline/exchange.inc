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
