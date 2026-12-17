static bool readyForWrite(){
 auto& a=Application::GetInstance();
 return a.GetDeviceState()==kDeviceStateIdle && !a.IsMediaPlaying();
}
static int duration(int i){
 return i<5?lengths[i]:int(sizes[i-5].load()/4000);
}
