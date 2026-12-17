    if(source.rfind("miu://",0)==0){
        while(IsDownloading()&&!IsPlaying())vTaskDelay(1);
        int id=atoi(source.c_str()+6);
        size_t bytes=0;
        if(auto data=miu::cachedAudio(id,&bytes)){
            ESP_LOGI("MiuStore","Playing local Web slot %d",id);
            size_t pos=96*(miu::seekSeconds.exchange(0)*1000/24);
            while(pos<bytes&&IsDownloading()&&IsPlaying()){
                size_t n=std::min<size_t>(4096,bytes-pos);
                if(!PushToBuffer(data+pos,n))return;
                pos+=n;
            }
            return;
        }
