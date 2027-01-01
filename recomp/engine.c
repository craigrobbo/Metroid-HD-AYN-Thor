#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include "cyc_core.h"
#include "hd.h"
#include "fx.h"
#include "cyc_run.h"
#include "cyc_render.h"
#include "cyc_hooks.h"
#include "cyc_state.h"
#include "cyc_ring.h"
#include "cyc_video.h"
#include "cyc_recomp.h"
#include "mod_runtime.h"
#include "metroid_ws.h"
#include "cycle_bridge.h"
#include "recomp_persistence/atomic_file.h"
const NESModHdPack *nes_mod_hd_pack(void){return NULL;}
int nes_mod_option_value(const char*a,const char*b,const char*c,char*d,uint32_t n){if(n)d[0]=0;return 0;}
int recomp_atomic_file_store(const char*path,const void*data,size_t len){
 char tmp[1024];
 if(snprintf(tmp,sizeof(tmp),"%s.tmp",path)>=sizeof(tmp))return 0;
 FILE *fp=fopen(tmp,"wb");if(!fp)return 0;
 int ok=fwrite(data,1,len,fp)==len && fflush(fp)==0 && fsync(fileno(fp))==0;
 if(fclose(fp)||!ok||rename(tmp,path)){unlink(tmp);return 0;}return 1;
}

#include "media.h"
void hds_volume(int music,int sfx);
#include "movement.h"
static int dying,posts,assists,gear_mask,gear_value;
static int borrowed_ammo;
static void assist(void){
 uint8_t*r=(void*)cyc_cpu_ram();
 if(r[29]||r[30]!=3||r[768]==7||r[768]==8)return;
 size_t n;uint8_t *m=(void*)cyc_cart_ram(&n);
 if(!m||n<=0x87a)return;
 if(assists&1){r[262]=0x90;r[263]=9+16*(m[0x877]>6?6:m[0x877]);}
 if(assists&2){
  if(!m[0x87a])borrowed_ammo=1;
  m[0x879]=m[0x87a]?m[0x87a]:5;
 }else if(borrowed_ammo){
  if(!m[0x87a]){m[0x879]=0;r[0x10e]=0;}
  borrowed_ammo=0;
 }
 if(gear_mask){
  m[0x878]=(m[0x878]&~gear_mask)|(gear_value&gear_mask);
  gear_mask=0;
 }
}
static int boot(const char*path){
 dying=posts=assists=gear_mask=borrowed_ammo=0;clear_motion(1);
 fx_reset();media_reset();
 FILE*fp=fopen(path,"rb");if(!fp)return 0;
 size_t len=131088;uint8_t*d=malloc(len);if(!d){fclose(fp);return 0;}
 int valid=fread(d,1,len,fp)==len && fgetc(fp)==EOF && cyc_load_ines(d,len);
 fclose(fp);if(valid)cues11(d);free(d);
 if(!valid||cyc_prg_hash()!=cyc_native_prg_hash)return 0;
 cyc_set_region(CYC_REGION_NTSC);
 cyc_power_on(0);cyc_run_power_on();
 cyc_set_audio_synthesis(CYC_AUDIO_SYNTH_BAND_LIMITED);
 if(!cyc_audio_enable(48000))return 0;
 if(!cyc_hooks_validate())return 0;
 met_cycle_init();metroid_ws_init();
 metroid_ws_enable(NES_ASPECT_16_9,MET_WS_HUD_EDGES);
 met_actors_configure(1,1,1);

 return 1;
}
static const uint32_t *step(uint8_t key,int *w,int *h){
 assist();cyc_video_apply_pending();
 cyc_set_controller(0,input_frame(key));

 cyc_run_frame();after_frame();assist();
 const uint8_t *state=cyc_cpu_ram();
 if(!dying&&!state[29]&&(state[768]==7||state[768]==8))dying=1;
 if(dying==1&&(state[29]||state[30]==4)){
  met_actors_reset();fx_reset();dying=2;
 }
 if(dying&&!state[29]&&state[30]==3&&state[768]!=7&&state[768]!=8)dying=0;
 cyc_presentation_sync();metroid_ws_post_nmi(cyc_ring_frame);
 cyc_render_frame_done();
 field_camera=hd_ready=0;
 const uint32_t *view=cyc_render_present(w,h);
 hd_finish();
 if(menu11()){*w=852;*h=480;return hd_pixels;}
 return view;
}
#ifndef __ANDROID__
#include <assert.h>
int main(){
 hd_load("assets/textures.bin");
 for(int run=0;run<2;run++){
  extern unsigned hd_misses,hd_poses;
  hd_misses=hd_poses=0;
  assert(boot("user.nes"));
  int16_t pcm[4096];int w,h,playing=0,signal=0;size_t total=0;
  char err[256]={0};uint64_t native=cyc_run_native_cycles;
  for(int i=0;i<1320;i++){
   uint8_t pad=i<420?(i%90<4?16:0):(i<680?0:i<870?2:1);
   if(i>690&&i%80<20)pad|=128;
   if(i>900&&i%14<4)pad|=64;
   hd_on=(i<800||i>=860);
   const uint32_t *view=step(pad,&w,&h);assert(view&&w==426&&h==240);
   if(!hd_on)assert(!hd_ready);
   if(i==795||i==900)assert(hd_ready);
   size_t n=cyc_audio_read(pcm,4096);total+=n;
   for(size_t j=0;j<n;j++)if(pcm[j])signal=1;
   const uint8_t*r=cyc_cpu_ram();
   if(!r[29]&&r[30]==3)playing++;
   if(i==660||i==795||i==1200){
    char name[80];snprintf(name,sizeof name,"frame%d.raw",i);
    FILE*f=fopen(name,"wb");fwrite(view,4,w*h,f);fclose(f);
    if(hd_ready){snprintf(name,sizeof name,"hd%d.raw",i);f=fopen(name,"wb");fwrite(hd_pixels,1,sizeof hd_pixels,f);fclose(f);}
   }
   if(i==900)assert(met_render_stats()->frames_wide>500);
   if(i==900&&!cyc_state_save_file("probe.state",err,sizeof err)){fprintf(stderr,"save %s\n",err);return 4;}
   if(i==1190&&!cyc_state_load_file("probe.state",err,sizeof err)){fprintf(stderr,"load %s\n",err);return 5;}
   if(!(i%120)){
    unsigned resident,extra,sprites,updates;met_actors_stats(&resident,&extra,&sprites,&updates);
    printf("%d: %dx%d mode %d %d pos %d %d pcm %zu wide %d actors %u + %u sprites %u\n",i,w,h,r[29],r[30],r[80],r[79],n,met_render_stats()->frames_wide,resident,extra,sprites);
   }
  }
  printf("native %llu audio %zu signal %d playing %d\n",(unsigned long long)(cyc_run_native_cycles-native),total,signal,playing);
  printf("HD whole poses %u, unmatched visible sprite tiles %u\n",hd_poses,hd_misses);
  assert(hd_poses>=450&&hd_misses<=4);
  assert(signal&&total>950000&&playing>200&&met_render_stats()->frames_wide>100);
  metroid_ws_disable();
 }
 return 0;
}
#endif
#ifdef __ANDROID__
#include <jni.h>
#include <android/native_window_jni.h>
static ANativeWindow *window;
static int width,height;
static char slotpath[1024];
#define API(name) Java_uk_thor_atlas_Main_##name
JNIEXPORT jint JNICALL API(openCore)(JNIEnv* env,jclass cls,jstring root,jstring profile){
 const char*dir=(*env)->GetStringUTFChars(env,root,NULL);
 if(!dir)return 0;
 char path[1024];
 snprintf(path,sizeof path,"%s/Game.nes",dir);
 snprintf(slotpath,sizeof slotpath,"%s/recomp-usa.state",dir);
 char texturepath[1024];
 snprintf(texturepath,sizeof texturepath,"%s/installed/textures-v5.bin",dir);
 hd_load(texturepath);
 snprintf(texturepath,sizeof texturepath,"%s/installed/media11.bin",dir);media_open(texturepath);
 (*env)->ReleaseStringUTFChars(env,root,dir);
 return boot(path)?48000:0;
}
JNIEXPORT void JNICALL API(surface)(JNIEnv* env,jclass cls,jobject s){
 if(window)ANativeWindow_release(window);
 window=s?ANativeWindow_fromSurface(env,s):NULL;
 width=height=0;
}
JNIEXPORT jbyteArray JNICALL API(snapshot)(JNIEnv* env,jclass cls){
 uint8_t *bytes=NULL;size_t n=0;char error[256];
 if(!cyc_state_save(&bytes,&n,error,sizeof error))return NULL;
 jbyteArray result=(*env)->NewByteArray(env,n);
 if(result)(*env)->SetByteArrayRegion(env,result,0,n,(const jbyte*)bytes);
 free(bytes);return result;
}
JNIEXPORT jboolean JNICALL API(restore)(JNIEnv* env,jclass cls,jbyteArray raw){
 char err[256];int ok=0;
 if(raw){
  int n=(*env)->GetArrayLength(env,raw);
  jbyte *data=(*env)->GetByteArrayElements(env,raw,NULL);
  if(data){ok=cyc_state_load((uint8_t*)data,n,err,sizeof err);
   (*env)->ReleaseByteArrayElements(env,raw,data,JNI_ABORT);}
 }else ok=cyc_state_load_file(slotpath,err,sizeof err);
 if(ok){dying=gear_mask=borrowed_ammo=0;clear_motion(0);fx_reset();media_reset();cyc_presentation_sync();}
 return ok;
}
JNIEXPORT void JNICALL API(closeCore)(JNIEnv* env,jclass cls){
 media_reset();if(media){munmap((void*)media,media_size);media=NULL;media_size=0;}metroid_ws_disable();hd_release();
}
static void present(const uint32_t *pixels,int w,int h){
 if(!pixels||!window||w<=0||h<=0)return;
 if(w!=width||h!=height){
  if(ANativeWindow_setBuffersGeometry(window,w,h,WINDOW_FORMAT_RGBX_8888))return;
  width=w;height=h;
 }
 ANativeWindow_Buffer buf;
 if(ANativeWindow_lock(window,&buf,NULL))return;
 if(buf.width>=w&&buf.height>=h&&buf.stride>=w&&(buf.format==WINDOW_FORMAT_RGBX_8888||buf.format==WINDOW_FORMAT_RGBA_8888)){
  for(int y=0;y<h;y++){
   uint32_t *row=(uint32_t*)buf.bits+y*buf.stride;
   for(int x=0;x<w;x++){
    uint32_t c=pixels[y*w+x];
    row[x]=0xff000000|((c&255)<<16)|(c&0xff00)|((c>>16)&255);
   }
  }
 }
 if(!ANativeWindow_unlockAndPost(window))posts++;
}
JNIEXPORT jboolean JNICALL API(roomPixels)(JNIEnv* env,jclass cls,jint id,jintArray pixels){
 static uint32_t room[128*120];
 if(!pixels||(*env)->GetArrayLength(env,pixels)!=128*120||(unsigned)id>=1024||
    !hd_map(id%32,id/32,room))return JNI_FALSE;
 (*env)->SetIntArrayRegion(env,pixels,0,128*120,(const jint*)room);
 return JNI_TRUE;
}
JNIEXPORT jboolean JNICALL API(fieldPixels)(JNIEnv* env,jclass cls,jintArray pixels,jboolean fill_tiles){
 static uint32_t field[512*384];
 if(!pixels||(*env)->GetArrayLength(env,pixels)!=512*384||!hds_field(field,fill_tiles))return JNI_FALSE;
 (*env)->SetIntArrayRegion(env,pixels,0,512*384,(const jint*)field);
 return JNI_TRUE;
}
JNIEXPORT jbyteArray JNICALL API(worldLayout)(JNIEnv*env,jclass cls){
 size_t size;const uint8_t*s=cyc_cart_ram(&size);
 if(!s||size<0x1400)return NULL;
 jbyte rooms[1024];
 for(int i=0;i<1024;i++)rooms[i]=s[0x1000+i]<64?s[0x1000+i]+1:0;
 jbyteArray result=(*env)->NewByteArray(env,1024);
 if(result)(*env)->SetByteArrayRegion(env,result,0,1024,rooms);
 return result;
}
static void readout(JNIEnv* env,jintArray stats,int w,int h){
 if(stats&&(*env)->GetArrayLength(env,stats)>=137){
  const uint8_t*r=cyc_cpu_ram();
  jint v[137]={r[29],r[30],r[80],r[79],r[262],r[263],0,w,h};
  size_t size=0;const uint8_t*s=cyc_cart_ram(&size);
  if(s&&size>=0x900){
   memcpy(&v[6],s+0x877,4);v[9]=s[0x87b];v[10]=s[0x87c];
   int bytes=s[0x886];
   if(bytes<=118&&!(bytes&1)){
    v[11]=bytes;for(int i=0;i<bytes;i++)v[12+i]=s[0x887+i];
   }
  }
  v[130]=r[0x74]&15;v[131]=r[0x99];v[132]=r[0x10a];v[133]=r[0x10b];
  // MapX/Y can point at a preloaded neighbour. Use the player's physical cell.
  const MetWsCells *cells=met_render_cells();
  int nt=r[0x30c]&1;
  v[2]=cells->cell_x[nt];v[3]=cells->cell_y[nt];
  v[134]=r[0x30e];v[135]=r[0x30d];
  if(v[135]>=240||!(cells->cell_x[nt]>=0 && cells->cell_y[nt]>=0))v[2]=255;
  v[136]=met_render_stats()->frames_wide;
  (*env)->SetIntArrayRegion(env,stats,0,137,v);
  if((*env)->GetArrayLength(env,stats)>=139){
   jint extra[]={dying,posts};
   (*env)->SetIntArrayRegion(env,stats,137,2,extra);
  }
 }
}
JNIEXPORT void JNICALL API(refresh)(JNIEnv* env,jclass cls,jintArray stats){
 readout(env,stats,width,height);
}
JNIEXPORT jint JNICALL API(frame)(JNIEnv* env,jclass cls,jint keys,jshortArray audio,jintArray stats,jboolean wide,jint effects,jint music,jint sfx,jint cheats,jint edits){
 assists=cheats;
 int mask=(edits>>8)&255;
 gear_mask|=mask;gear_value=(gear_value&~mask)|(edits&mask);
 int pack=media&&wide&&(effects&128);
 if(pack_playing!=pack){media_reset();pack_playing=pack;}
 hds_volume(music,sfx);
 int w=0,h=0;
 uint8_t pad=((keys&256)>>1)|((keys&1)<<6)|((keys&4)<<3)|((keys&8)<<1)|
             ((keys&16)>>1)|((keys&32)>>3)|((keys&64)>>5)|((keys&128)>>7);
 hds_keys=keys;hds_easy=effects&512;hds_modern=effects&1024;hds_weather=effects&2048;
 shaft_fill_enabled=(effects&256)!=0;
 hd_on=wide;fx_options=effects&15;beam_strength=(effects>>4)&7;
 const uint32_t *pixels=step(pad,&w,&h);
 if(hd_ready){pixels=hd_pixels;w=852;h=480;}
 present(pixels,w,h);
 static int16_t samples[8192];
 size_t n=cyc_audio_read(samples,4096);
 if(n*2>(*env)->GetArrayLength(env,audio))return 0;
 if(pack)media_mix(samples,n,music,sfx,cyc_cpu_ram());
 else for(size_t i=n;i>0;i--)samples[2*i-1]=samples[2*i-2]=samples[i-1];
 (*env)->SetShortArrayRegion(env,audio,0,n*2,samples);
 readout(env,stats,w,h);
 return n*2;
}
#endif
