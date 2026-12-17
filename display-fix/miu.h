#pragma once
#include "features/music/esp32_music.h"
#include "features/music/esp32_radio.h"
#include <esp_random.h>
#include <algorithm>
#include <atomic>
#include "../wifi/sync.h"
namespace miu {
void startWeb(){
 if(xTaskCreate(listenWeb,"miu_sync",6144,nullptr,3,nullptr)!=pdPASS)
 ESP_LOGE("MiuSync","Cannot create task");
}
static int listStart=0;
static bool online=false;
#include "../firmware/covers.inc"
extern std::atomic<int> seekSeconds;
constexpr const char* names[]={"Nếu Em Hết Thương Rồi","Một Năm Mới Bình An","FIP","FIP Jazz","FIP Groove"};
constexpr const char* shortNames[]={"Neu Em Het Thuong Roi","Mot Nam Moi Binh An","FIP","FIP Jazz","FIP Groove"};
constexpr const char* streams[]={"https://icecast.radiofrance.fr/fip-midfi.mp3","https://icecast.radiofrance.fr/fipjazz-midfi.mp3","https://icecast.radiofrance.fr/fipgroove-midfi.mp3"};
constexpr int lengths[]={426,253,0,0,0};
constexpr unsigned purple=0xc2a5ff, ink=0x211f2d, muted=0xbab3ce;
static std::atomic<bool> visible{false}, pending{false};
bool panelVisible(){return visible.load();}
static lv_obj_t *volLabel, *favLabel, *shuffleLabel, *repeatLabel;
static int lastLit=-1;
static void setText(lv_obj_t* label,const char* text){
 if(strcmp(lv_label_get_text(label),text)!=0)lv_label_set_text(label,text);
}
static int track=0, page=0, start=0, lastSec=0, rows[5], count=0;
static bool fav[65]={}, shuffle=false, repeat=false, started=false, failed=false;
static lv_obj_t *panel=nullptr,*clockLabel,*playLabel,*wave[50];
static lv_image_dsc_t cover{};
static lv_timer_t* timer=nullptr;
static AudioStreamPlayer* player(){
 auto& a=Application::GetInstance();
 if(track<2||track>=5)return a.GetMusic();
 return a.GetRadio();
}
static lv_obj_t* box(int x,int y,int w,int h,unsigned color,int r=0){
 auto o=lv_obj_create(panel);
 lv_obj_remove_style_all(o);
 lv_obj_set_pos(o,x,y);lv_obj_set_size(o,w,h);
 lv_obj_set_style_bg_color(o,lv_color_hex(color),0);
 lv_obj_set_style_bg_opa(o,LV_OPA_COVER,0);
 lv_obj_set_style_radius(o,r,0);
 lv_obj_remove_flag(o,LV_OBJ_FLAG_SCROLLABLE);
 return o;
}
static lv_obj_t* label(int x,int y,int w,const char* text,unsigned color=0xffffff,const lv_font_t* font=&lv_font_montserrat_14){
 auto l=lv_label_create(panel);lv_label_set_text(l,text);
 lv_obj_set_style_text_font(l,font,0);lv_obj_set_style_text_color(l,lv_color_hex(color),0);
 lv_obj_set_style_text_align(l,LV_TEXT_ALIGN_CENTER,0);lv_obj_set_width(l,w);lv_obj_set_pos(l,x,y);
 return l;
}
static void update(){
 auto p=player();
 bool running=p && p->IsPlaying();
 int sec=running?start+int(p->GetPlayTimeMs()/1000):0;
 if(running){lastSec=sec;started=true;}
 if(page)return;
 setText(playLabel,(running&&!p->IsPaused())?LV_SYMBOL_PAUSE:LV_SYMBOL_PLAY);
 char msg[32];
 snprintf(msg,sizeof(msg),"%d:%02d",sec/60,sec%60);
 setText(clockLabel,failed?"Error":msg);
 int lit=track<2?std::clamp(1+sec*50/lengths[track],1,50):(running?50:0);
 if(lastLit!=lit){
  for(int i=0;i<50;i++){
   if(lastLit>=0 && (i<lastLit)==(i<lit))continue;
   lv_obj_set_style_bg_color(wave[i],lv_color_hex(i<lit?purple:0x736989),0);
  }
  lastLit=lit;
 }
 snprintf(msg,sizeof(msg),"%d",Board::GetInstance().GetAudioCodec()->output_volume());
 setText(volLabel,msg);
 setText(favLabel,fav[track]?"* ON":"* OFF");
 auto tint=[](lv_obj_t* obj,unsigned rgb){
  auto color=lv_color_hex(rgb);
  if(!lv_color_eq(lv_obj_get_style_text_color(obj,LV_PART_MAIN),color))
   lv_obj_set_style_text_color(obj,color,0);
 };
 tint(favLabel,fav[track]?purple:muted);
 tint(shuffleLabel,shuffle?purple:muted);
 tint(repeatLabel,repeat?purple:muted);
}
static void refresh(bool full);
static void catalogChanged(){
 if(visible && page){listStart=0;refresh(true);}
}
static void play(int id,int offset=0){
 if(id>=5 && (id>=5+library.count||!connected())){
 page=4;refresh(true);return;
 }
 auto& a=Application::GetInstance();
 a.StopAllMedia();
 track=id;start=offset;lastSec=offset;started=false;page=0;
 seekSeconds=offset;
 if(id<2)failed=!a.PlayMusic(names[id],id?"Sơn Tùng M-TP":"Châu Khải Phong");
 else if(id>=5)failed=!a.PlayMusic("miu://"+std::to_string(id-4),"Miu WiFi");
 else failed=!WifiStation::GetInstance().IsConnected() || !a.PlayRadioUrl(streams[id-2],names[id]);
 refresh(true);
}
static int next(int d){
 int n=track<2?2:3,base=track<2?0:2;
 if(track>=5){base=5;n=library.count;if(n<2)return track;}
 if(shuffle)d=1+esp_random()%(n-1);
 return base+(track-base+n+d)%n;
}
static void tick(lv_timer_t*){
 if(!visible || pending.exchange(true))return;
 Application::GetInstance().Schedule([](){
 if(visible){
 auto p=player();
 if(!page && track<2 && started && p && !p->IsPlaying() && lastSec>=lengths[track]-4)
 play(repeat?track:next(1));
 else refresh(page==4 && online!=connected());
 }
 pending=false;
 });
}
static void refresh(bool full){
 if(!lvgl_port_lock(1000))return;
 if(!timer)timer=lv_timer_create(tick,600,nullptr);
 if(!panel){
 panel=lv_obj_create(lv_layer_top());lv_obj_remove_style_all(panel);
 lv_obj_set_size(panel,320,240);lv_obj_set_pos(panel,0,0);
 lv_obj_remove_flag(panel,LV_OBJ_FLAG_SCROLLABLE);
 lv_obj_set_style_bg_color(panel,lv_color_hex(ink),0);
 lv_obj_set_style_bg_opa(panel,LV_OPA_COVER,0);
 }
 if(full){
 lv_obj_clean(panel);lastLit=-1;
 if(page){
 online=connected();
 label(0,12,44,LV_SYMBOL_LEFT,purple);
 label(44,12,165,page==1?"MP3":page==2?"RADIO":page==3?"FAVORITES":online?"WEB  /  Wi-Fi":"WEB  /  Offline",purple);
 int ids[65],total=0;
 for(int i=0;i<5+library.count;i++)
 if(page==1?i<2:page==2?(i>=2&&i<5):page==3?fav[i]:i>=5)ids[total++]=i;
 if(listStart>=total)listStart=0;
 if(listStart)label(212,12,54,LV_SYMBOL_UP,purple);
 if(listStart+5<total)label(266,12,54,LV_SYMBOL_DOWN,purple);
 count=0;
 for(int j=listStart;j<total&&count<5;j++){
 int i=ids[j],y=40+count*40;rows[count++]=i;
 box(5,y,310,38,track==i?0x493966:0x302c42,8);
 auto name=label(10,y+10,260,i<5?shortNames[i]:library.title[i-5]);
 lv_label_set_long_mode(name,LV_LABEL_LONG_DOT);
 lv_obj_set_height(name,20);
 label(265,y+10,50,LV_SYMBOL_PLAY,purple);
 }
 if(!count)label(0,106,320,page==4?(online?"Them MP3 tren web":"Mo Miu Music tren may tinh"):"Tap the star to save a song",muted);
 }else{
 cover.header.magic=LV_IMAGE_HEADER_MAGIC;cover.header.cf=LV_COLOR_FORMAT_RGB565;
 cover.header.w=304;cover.header.h=80;cover.header.stride=608;
 cover.data_size=sizeof(pixels[0]);cover.data=(const uint8_t*)pixels[track<5?track:0];
 auto img=lv_image_create(panel);lv_image_set_src(img,&cover);lv_obj_set_pos(img,8,6);
 if(track>=5){
 box(90,6,222,80,ink);
 label(95,7,162,"MIU  /  WI-FI",purple);
 auto text=label(96,32,162,library.title[track-5]);
 lv_label_set_long_mode(text,LV_LABEL_LONG_DOT);
 lv_obj_set_height(text,45);
 }
 label(267,7,49,LV_SYMBOL_CLOSE,muted);
 favLabel=label(265,62,50,fav[track]?"* ON":"* OFF",fav[track]?purple:muted);
 for(int i=0;i<50;i++){int h=4+(i*37+i*i*11)%19;wave[i]=box(11+i*6,101-h/2,3,h,purple,1);}
 clockLabel=label(0,113,60,"0:00",muted);
 label(254,113,64,track==0?"7:06":track==1?"4:13":track>=5?"Wi-Fi":"LIVE",muted);
 shuffleLabel=label(0,149,64,LV_SYMBOL_SHUFFLE,shuffle?purple:muted,&lv_font_montserrat_20);
 label(64,149,64,LV_SYMBOL_PREV,0xffffff,&lv_font_montserrat_20);
 box(134,135,52,52,purple,26);
 playLabel=label(128,149,64,LV_SYMBOL_PLAY,ink,&lv_font_montserrat_20);
 label(192,149,64,LV_SYMBOL_NEXT,0xffffff,&lv_font_montserrat_20);
 repeatLabel=label(256,149,64,LV_SYMBOL_LOOP,repeat?purple:muted,&lv_font_montserrat_20);
 box(0,195,320,45,0x2c283c);
 label(0,209,48,"MP3",purple);
 label(48,209,48,"Web",purple);
 label(96,209,56,"Radio");
 label(152,209,42,"Fav");
 label(194,209,40,LV_SYMBOL_MINUS);
 char vol[12];snprintf(vol,sizeof(vol),"%d",Board::GetInstance().GetAudioCodec()->output_volume());
 volLabel=label(234,209,46,vol,purple);
 label(280,209,40,LV_SYMBOL_PLUS);
 }
 }
 update();lvgl_port_unlock();
}
static void action(bool hold,int x,int y){
 auto& a=Application::GetInstance();
 if(!visible){
 if(!hold||!a.GetMusic()||!a.GetRadio())return;
 if(a.GetDeviceState()!=kDeviceStateIdle && !a.IsMediaPlaying())return;
 visible=true;
 if(auto viz=a.GetMusicVisualizer();viz && viz->IsRunning())viz->Stop();
 Board::GetInstance().GetDisplay()->SetMediaOverlayActive(true);
 page=0;refresh(true);ESP_LOGI("MiuMusic","UI open");return;
 }
 if(hold || (!page && x>=264 && y<40)){
 visible=false;
 if(lvgl_port_lock(0)){if(panel)lv_obj_delete(panel);panel=nullptr;lvgl_port_unlock();}
 a.StopAllMedia();Board::GetInstance().GetDisplay()->SetMediaOverlayActive(false);started=false;start=0;return;
 }
 const int previousPage=page;
 if(page){
 if(y<40){
 if(x>=266&&count==5)listStart+=5;
 else if(x>=210&&x<266)listStart=std::max(0,listStart-5);
 else if(x<210)page=0;
 }
 else if((y-40)/40<count){play(rows[(y-40)/40]);return;}
 }else if(y<87){
 if(x>=250)fav[track]=!fav[track];
 }else if(y<131){
 if(track<2){play(track,std::min(lengths[track]-2,std::max(0,(x-10)*lengths[track]/300)));return;}
 }else if(y<195){
 switch(x/64){
 case 0:shuffle=!shuffle;break;
 case 1:play(next(-1));return;
 case 2:{
 auto p=player();
 if(!p || !p->IsPlaying()){play(track);return;}
 if(p->IsPaused())p->ResumeStream();else p->PauseStream();
 break;}
 case 3:play(next(1));return;
 case 4:repeat=!repeat;break;
 }
 }else if(x<194){listStart=0;page=x<48?1:x<96?4:x<152?2:3;}
 else{
 auto c=Board::GetInstance().GetAudioCodec();
 c->SetOutputVolume(std::clamp(int(c->output_volume())+(x<257?-5:5),0,100));
 }
 refresh(previousPage!=0 || page!=0);
}
static bool gesture(TouchGesture g,int x,int y){
 bool hold=g==TOUCH_GESTURE_LONG_PRESS;
 if(!hold&&!visible)return false;
 if(hold||g==TOUCH_GESTURE_TAP||g==TOUCH_GESTURE_DOUBLE_TAP)
 Application::GetInstance().Schedule([=](){action(hold,x,y);});
 return true;
}
}

