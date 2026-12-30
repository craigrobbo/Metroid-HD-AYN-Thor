#include "libretro.h"
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <algorithm>
#ifdef __ANDROID__
#include <jni.h>
#include <android/native_window_jni.h>
static ANativeWindow *win;
#endif
extern "C" unsigned retro_thor_stats();
extern "C" const char *retro_thor_hd(int*);
extern "C" void retro_thor_history(int*);
static std::string root,path,profile="probe";
static unsigned buttons,w,h;
static std::vector<int16_t> samples;
static bool env(unsigned op, void *p) {
 switch(op){
 case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
  *(const char**)p=root.c_str(); return true;
 case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:return *(retro_pixel_format*)p==RETRO_PIXEL_FORMAT_XRGB8888;
 case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*)p=false;return true;
 case RETRO_ENVIRONMENT_SET_GEOMETRY:case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:return true;
 case RETRO_ENVIRONMENT_GET_VARIABLE:{
  auto v=(retro_variable*)p;
  if(!strcmp(v->key,"mesen_palette")){v->value="Default";return true;}
  if(!strcmp(v->key,"mesen_audio_sample_rate")){v->value="48000";return true;}
  v->value=nullptr;return false;}
 default:return false;
 }
}
static int16_t input(unsigned port,unsigned dev,unsigned idx,unsigned id){
 if(port||dev!=RETRO_DEVICE_JOYPAD)return 0;
 return id==RETRO_DEVICE_ID_JOYPAD_MASK?buttons:(id<16?(buttons>>id)&1:0);
}
static size_t batch(const int16_t *p,size_t n){
 if(n && p && n<=8192)samples.insert(samples.end(),p,p+2*n);
 return n;
}
static void sound(int16_t l,int16_t r){samples.push_back(l);samples.push_back(r);}
extern "C" void retro_thor_wide(uint32_t*,int*,bool);
static std::vector<uint32_t> expanded;
static int wideStatus,edgeFrames;
static bool wideRequested;
static void advance(bool request){
 wideRequested=request;
 wideStatus=0;
 if(request){
  expanded.resize(684*480);
  for(int y=0;y<480;y++){
   auto* row=expanded.data()+y*684;
   std::fill_n(row,86,0xff000000u);
   std::fill_n(row+598,86,0xff000000u);
  }
 }
 retro_thor_wide(request?expanded.data():nullptr,&wideStatus,false);
 retro_run();
 retro_thor_wide(nullptr,nullptr,false);
 if(wideStatus&256){wideStatus&=255;if(edgeFrames<99999999)++edgeFrames;}
}
static unsigned lastPixel;
#ifndef __ANDROID__
static unsigned wideFrames;
static bool marker;
#endif
static void video(const void *pixels,unsigned width,unsigned height,size_t pitch){
 if(!pixels||!width||!height||pitch<width*4)return;
 if(wideRequested&&width==512&&height==480){
  for(unsigned y=0;y<height;y++)memcpy(expanded.data()+y*684+86,(const char*)pixels+pitch*y,512*4);
#ifndef __ANDROID__
  if((wideStatus&255)==(getenv("DOOR")?6:getenv("SHAFT")?5:4)){
   ++wideFrames;
   if(wideFrames==30&&getenv("WIDE_DUMP")){
    FILE* out=fopen(getenv("WIDE_DUMP"),"wb");
    if(out){fwrite(expanded.data(),4,expanded.size(),out);fclose(out);}
   }
  }
#endif
  pixels=expanded.data();width=684;pitch=684*4;
 }
 lastPixel=((const unsigned*)((const char*)pixels+pitch*(height/2)))[width/2];
#ifdef __ANDROID__
 if(!win)return;
 if(w!=width||h!=height){
  if(ANativeWindow_setBuffersGeometry(win,width,height,WINDOW_FORMAT_RGBX_8888))return;
 }
#endif
 w=width;h=height;
#ifndef __ANDROID__
 if(!marker && getenv("EXPECT_HD")){
  for(unsigned y=0;y<h&&!marker;y++){
   auto row=(const unsigned*)((const char*)pixels+pitch*y);
   for(unsigned x=0;x<w;x++)if((row[x]&0xffffff)==0x1e64dc){marker=true;break;}
  }
 }
#endif
#ifdef __ANDROID__
 ANativeWindow_Buffer b;
 if(ANativeWindow_lock(win,&b,nullptr))return;
 for(int y=0;y<std::min(int(h),b.height);y++){
  const unsigned *src=(const unsigned*)((const char*)pixels+y*pitch);
  auto dst=(unsigned*)b.bits+y*b.stride;
  for(int x=0;x<std::min(int(w),b.width);x++){
   unsigned c=src[x];dst[x]=0xff000000|(c&0xff00)|((c>>16)&255)|(c<<16);
  }
 }
 ANativeWindow_unlockAndPost(win);
#endif
}
static void battery(bool save){
 auto n=retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
 auto ram=retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
 if(!n||!ram||n>8388608)return;
 auto name=root+"/"+profile+".sav",tmp=name+".new";
 FILE *f=fopen((save?tmp:name).c_str(),save?"wb":"rb");if(!f)return;
 if(save){bool ok=fwrite(ram,1,n,f)==n;if(!fclose(f)&&ok)rename(tmp.c_str(),name.c_str());}
 else{std::vector<unsigned char> buf(n);if(fread(buf.data(),1,n,f)==n)memcpy(ram,buf.data(),n);fclose(f);}
}
static int start(const char* folder){
 retro_thor_wide(nullptr,nullptr,true);wideRequested=false;edgeFrames=0;
 root=folder;path=root+"/Game.nes"; w=h=buttons=0;
 retro_set_environment(env);retro_set_video_refresh(video);
 retro_set_audio_sample(sound);retro_set_audio_sample_batch(batch);
 retro_set_input_poll([]{});retro_set_input_state(input);retro_init();
 retro_game_info g{path.c_str(),nullptr,0,nullptr};
 if(!retro_load_game(&g)){retro_deinit();return 0;}
 battery(false);
 retro_set_controller_port_device(0,RETRO_DEVICE_JOYPAD);
 retro_system_av_info av{};retro_get_system_av_info(&av);
 return int(av.timing.sample_rate);
}
static bool state(bool load){
 auto name=root+"/"+profile+".bin",tmp=name+".new";
 auto n=retro_serialize_size();if(!n||n>32000000)return false;
 std::vector<unsigned char> data(n);
 if(load){
  FILE*f=fopen(name.c_str(),"rb");if(!f)return false;
  bool ok=fread(data.data(),1,n,f)==n;fclose(f);
  return ok&&retro_unserialize(data.data(),n);
 }
 if(!retro_serialize(data.data(),n))return false;
 FILE*f=fopen(tmp.c_str(),"wb");if(!f)return false;
 bool ok=fwrite(data.data(),1,n,f)==n;
 return !fclose(f)&&ok&&!rename(tmp.c_str(),name.c_str());
}
static void stop(){battery(true);retro_unload_game();retro_deinit();}
#ifdef __ANDROID__
#define JNI(name) extern "C" JNIEXPORT
extern "C" JNIEXPORT jint JNICALL Java_uk_thor_atlas_Main_openCore(JNIEnv*e,jclass,jstring s,jstring id){
 auto q=e->GetStringUTFChars(id,nullptr);profile=q;e->ReleaseStringUTFChars(id,q);
 auto p=e->GetStringUTFChars(s,nullptr);int rate=start(p);e->ReleaseStringUTFChars(s,p);return rate;
}
extern "C" JNIEXPORT jstring JNICALL Java_uk_thor_atlas_Main_inspectHD(JNIEnv*e,jclass,jintArray info){
 int status[6]={};
 const char* err=retro_thor_hd(status);
 e->SetIntArrayRegion(info,0,6,status);
 std::string shortError(err);
 if(shortError.size()>240)shortError.resize(240);
 for(char& ch:shortError)if((unsigned char)ch>=127||ch<32)ch='?';
 return e->NewStringUTF(shortError.c_str());
}
extern "C" JNIEXPORT void JNICALL Java_uk_thor_atlas_Main_surface(JNIEnv*e,jclass,jobject s){
 if(win)ANativeWindow_release(win);
 win=s?ANativeWindow_fromSurface(e,s):nullptr;w=h=0;
}
extern "C" JNIEXPORT jint JNICALL Java_uk_thor_atlas_Main_frame(JNIEnv*e,jclass,jint keys,jshortArray audio,jintArray stats,jboolean wide){
 samples.clear();buttons=keys;advance(wide);
 int n=std::min((int)samples.size(),e->GetArrayLength(audio));
 if(n)e->SetShortArrayRegion(audio,0,n,samples.data());
 if(stats){
  auto r=(unsigned char*)retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
  if(r&&retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)>=2048){
   jint v[137]={r[0x1d],r[0x1e],r[0x50],r[0x4f],r[0x106],r[0x107],(int)retro_thor_stats(),(int)w,(int)h};
   retro_thor_history(v+9);
   v[130]=r[0x74];v[131]=r[0x99];v[132]=r[0x10a];v[133]=r[0x10b];
   int status[6]={};retro_thor_hd(status);v[134]=status[5];
   v[135]=wideStatus;v[136]=edgeFrames;e->SetIntArrayRegion(stats,0,137,v);
  }
 }
 return n;
}
extern "C" JNIEXPORT jboolean JNICALL Java_uk_thor_atlas_Main_slot(JNIEnv*,jclass,jboolean load){return state(load);}
extern "C" JNIEXPORT void JNICALL Java_uk_thor_atlas_Main_closeCore(JNIEnv*,jclass){stop();}
#else
int testRun(int argc,char**argv){
 if(argc!=3)return 2;
 wideFrames=0;marker=false;int rate=start(argv[1]);if(!rate)return 3;
 int status[6]={};auto msg=retro_thor_hd(status);
 printf("HD scale %d images %d tile definitions %d paths fixed %d patch %d error %s\n",status[0],status[1],status[2],status[3],status[4],msg);fflush(stdout);
 if(getenv("PARSE_ONLY")){stop();return status[0]==2?0:5;}
 if(getenv("OLD_ATLAS")){bool ok=state(true);printf("0.1 state restored %d\n",ok);stop();return ok?0:1;}
 int count=0;unsigned first=0;bool changed=false;
 for(int f=0;f<125;f++){
  if(getenv("FULL_TEST")&&f%10==0){printf("frame %d\n",f);fflush(stdout);}
  samples.clear();buttons=f>=60?256:0;advance(getenv("WIDE_TEST")!=nullptr);count+=samples.size();
  if(f==40)first=lastPixel;
  if(f>40&&first!=lastPixel)changed=true;
 }
 auto r=(unsigned char*)retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM);
 if(getenv("WIDE_DUMP")){
  retro_thor_hd(status);
  printf("Corridor test %ux%u, status %d, matched frames %u, HD %d, samples %d\n",w,h,wideStatus,wideFrames,status[5],count);
  printf("Edge frames %d\n",edgeFrames);
  bool ok=((getenv("PIECES")||getenv("EARLY"))?edgeFrames>=115:edgeFrames==0)&&wideFrames>=120&&w==684&&h==480&&status[5]&&count>0;
  stop();return ok?0:4;
 }
 bool ram=r&&r[0x50]==14&&r[0x4f]==12;
 bool pad=r&&r[0x51]==1;
 int q[121]={};retro_thor_history(q);
 bool hist=q[0]==1&&q[1]==0&&q[2]==2&&q[3]==0x4e&&q[4]==0x10;
 printf("History read %d\n",hist);
 bool saved=state(false);if(r)r[0x50]=9;
 bool loaded=state(true)&&r&&r[0x50]==14;
 printf("video %ux%u pixel %08x changed %d audio %d samples %d RAM %d pad %d save %d restore %d stats %x\n",w,h,lastPixel,changed,rate,count,ram,pad,saved,loaded,retro_thor_stats());
 retro_thor_hd(status);printf("HD draw %d, marker pixel %d\n",status[5],marker);
 bool ok=(!getenv("EXPECT_HD")||(marker&&status[5]&&status[3]&&status[4]==1))&&hist&&w==unsigned(atoi(argv[2]))&&count&&ram&&pad&&saved&&loaded&&(changed||marker);
 if(getenv("WIDE_TEST")){
  printf("Wide status %d, matched frames %u\n",wideStatus,wideFrames);
  ok=ok&&wideFrames==0;
 }
 stop();return ok?0:4;
}
int main(int argc,char**argv){int r=testRun(argc,argv);return r?r:testRun(argc,argv);}
#endif
