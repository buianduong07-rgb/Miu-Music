bool spokenPlay(const std::string& text){
 auto q=normalized(text);
 if(q.rfind("miuoi",0)==0)q.erase(0,5);
 if(q=="phatnhac"||q=="monhac"||q=="momiumusic"||q=="playmusic"||q=="batnhac"){
  return voice("");
 }
 return false;
}
