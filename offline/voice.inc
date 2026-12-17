static std::string normalized(const std::string& s){
 static const char* groups[]={"àáạảãâầấậẩẫăằắặẳẵÀÁẠẢÃÂẦẤẬẨẪĂẰẮẶẲẴ","èéẹẻẽêềếệểễÈÉẸẺẼÊỀẾỆỂỄ","ìíịỉĩÌÍỊỈĨ","òóọỏõôồốộổỗơờớợởỡÒÓỌỎÕÔỒỐỘỔỖƠỜỚỢỞỠ","ùúụủũưừứựửữÙÚỤỦŨƯỪỨỰỬỮ","ỳýỵỷỹỲÝỴỶỸ","đĐ"};
 std::string out;
 for(size_t p=0;p<s.size();){
  unsigned char c=s[p];
  if(c<128){if(isalnum(c))out+=tolower(c);p++;continue;}
  size_t bytes=c>=240?4:c>=224?3:2;
  auto v=s.substr(p,bytes);
  for(int j=0;j<7;j++)if(strstr(groups[j],v.c_str())){out+="aeiouyd"[j];break;}
  p+=bytes;
 }
 return out;
}
bool voice(const std::string& song){
 auto q=normalized(song);
 int id=-1;
 if(q.empty()||q=="phatnhac"||q=="monhac"||q=="music"||q=="playmusic"||q=="nghenhac"||q=="random"||q=="batky"||q=="nhac"||q=="miumusic"){
  id=(track>=5&&track<5+library.count&&(saved(track-5)||connected()))?track:0;
 }else{
  for(int i=0;i<5+library.count;i++){
   if(i>=2&&i<5)continue;
   auto name=normalized(i<2?shortNames[i]:library.title[i-5]);
   if(name.empty())continue;
   if(name==q){id=i;break;}
   if(q.size()>=3&&(name.find(q)!=std::string::npos||q.find(name)!=std::string::npos))id=i;
  }
 }
 if(id<0||(id>=5&&!saved(id-5)&&!connected()))return false;
 auto& a=Application::GetInstance();
 if(a.GetDeviceState()==kDeviceStateSpeaking)a.AbortSpeaking(kAbortReasonNone);
 if(a.GetDeviceState()==kDeviceStateListening)a.ToggleChatState();
 if(a.GetDeviceState()!=kDeviceStateIdle)a.SetDeviceState(kDeviceStateIdle);
 if(!visible)action(true,0,0);
 if(!visible)return false;
 ESP_LOGI("MiuVoice","Voice -> Miu Music %d",id);
 play(id);
 return !failed;
}
