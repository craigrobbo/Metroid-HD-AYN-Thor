// Private pack runtime. Each voice streams from a bounded region of the local
// cache. The original driver continues to run for timing and cue selection.
#include "cyc_presentation.h"
#include "../MesenCE-master/Utilities/Audio/stb_vorbis.h"
#include <sys/stat.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <math.h>
enum { MW=852,MH=480,MP=MW*MH,VOICES=10 };
static const uint8_t *media;
static size_t media_size;
static int media_open(const char *path){
 if(media)return 1;
 int f=open(path,O_RDONLY);struct stat st;
 if(f<0)return 0;
 if(fstat(f,&st)||st.st_size<512+8*MP+64*20*24*4||st.st_size>128*1024*1024){close(f);return 0;}
 void *p=mmap(NULL,st.st_size,PROT_READ,MAP_PRIVATE,f,0);close(f);
 if(p==MAP_FAILED)return 0;
 if(memcmp(p,"HDSB",4)){munmap(p,st.st_size);return 0;}
 media=p;media_size=st.st_size;return 1;
}
static uint32_t read32(const void *p){uint32_t n;memcpy(&n,p,4);return n;}
static stb_vorbis *stream_open(int id){
 if(!media||id<1||id>=96)return NULL;
 size_t at=read32(media+4*id);
 if(!at||at+4>media_size)return NULL;
 unsigned n=read32(media+at);
 if(at+4+n>media_size)return NULL;
 return stb_vorbis_open_memory(media+at+4,n,NULL,NULL);
}
typedef struct {
 stb_vorbis *decoder;
 int id,rate,pos,len,loop,phase;
 short pcm[2048];
} Voice;
static Voice voices[VOICES];
static int cue=-1,tail,prev[5],last_pause,last_choice=-1,last_error,pack_playing;
static float bg_gain,fx_gain;
static void stop_voice(Voice *v){
 if(v->decoder)stb_vorbis_close(v->decoder);
 v->decoder=NULL;
}
static void media_reset(void){
 for(int i=0;i<VOICES;i++)stop_voice(voices+i);
 memset(prev,0,sizeof prev);tail=last_pause=last_error=pack_playing=0;
 cue=last_choice=-1;bg_gain=fx_gain=0;
}
static int play_voice(Voice *v,int id,int loop){
 stop_voice(v);v->decoder=stream_open(id);
 if(!v->decoder)return 0;
 v->rate=stb_vorbis_get_info(v->decoder).sample_rate;
 v->id=id;v->phase=v->pos=v->len=0;v->loop=loop;
 return 1;
}
static void play_fx(int id){
 if(id)play_voice(&voices[1+(tail++%(VOICES-1))],32+id,0);
}
// Compare the driver's active pointer table with the loaded USA cartridge.
// Some one-shots and area songs share the same continuation bit.
static uint8_t headers11[7][12][8];
static void cues11(const uint8_t *rom){
 for(int b=0;b<7;b++)for(int i=0;i<12;i++){
  int offset=16384*b;
  memcpy(headers11[b][i],rom+offset+15681+rom[offset+15370+i]+5,8);
 }
}
static int track_for(const uint8_t *r){
 static const int areas[]={7,4,3,19,0};
 int area=r[0x74]&15,m=r[0x68d];
 if(!m||r[29]>1)return -1;
 if(r[29]==1&&m==16)return 11;
 for(int i=0;i<12;i++)for(int b=0;b<7;b++)
  if(!memcmp(headers11[b][i],r+0x630,8))
   return i==1?(area==2?18:area==4?20:area==3?19:area<5?areas[area]:-1):i;
 if(area>4)return -1;
 if(m==1)return areas[area];
 if(m==128)return 8;
 if(m==64)return 9;
 return -1;
}
static int cue_fx(const uint8_t *r,int group,int flag){
 static const int sfx[5][8]={
  {0,0,1,5,4,3,2,0},{19,11,12,16,13,15,10,9},{0},
  {24,23,22,21,27,25,20,26},{8,6,7,0,0,0,0,0}};
 int i=0;while(i<7&&!(flag&(1<<i)))i++;
 int id=sfx[group][i];
 if(id==13){if(r[0x61f]&1)return 18;if(r[0x61f]&0x80)return 19;}
 if(id==16&&r[0x68d]==4)return 17;
 return id;
}
static int menu_choice(void){
 for(int i=0;i<256;i+=4)if(g_ppu_oam[i+1]==0x6e&&(g_ppu_oam[i]==96||g_ppu_oam[i]==120))return g_ppu_oam[i]==120;
 return last_choice==1;
}
static void media_events(const uint8_t *r){
 int track=track_for(r);
 if(r[29]>1||r[30]==240)return;
 int paused=r[0x602]!=0;
 if(paused!=last_pause)play_fx(44);
 last_pause=paused;
 if(track!=cue&&!paused){
  stop_voice(voices);cue=track;
  if(track>=0)play_voice(voices,1+track,track!=8&&track!=9&&track!=10);
 }
 if(r[29]==1&&r[31]==22){
  int choice=menu_choice();
  if(last_choice>=0&&choice!=last_choice&&choice<224)play_fx(21);
  last_choice=choice;
 }else last_choice=-1;
 if(r[29]==1&&r[31]==25&&!last_error)play_fx(8);
 last_error=r[29]==1&&r[31]==25;
 for(int g=0;g<5;g++){
  int flags=r[0x688+g];
  if(flags&&flags!=prev[g]&&r[29]<=1&&!paused)play_fx(cue_fx(r,g,flags));
  prev[g]=flags;
 }
}
static int refill(Voice *v){
 v->pos=0;
 v->len=stb_vorbis_get_samples_short_interleaved(v->decoder,2,v->pcm,2048);
 if(!v->len&&v->loop&&stb_vorbis_seek_start(v->decoder))
  v->len=stb_vorbis_get_samples_short_interleaved(v->decoder,2,v->pcm,2048);
 if(!v->len)stop_voice(v);
 return v->len;
}
static short limit_sample(float x){
 float a=fabsf(x);
 if(a>24576){float d=a-24576;a=24576+8000*d/(8000+d);}
 return (short)(x<0?-a:a);
}
static void media_mix(short *dst,int frames,int music,int sfx,const uint8_t *r){
 media_events(r);
 for(int i=0;i<frames;i++){
  bg_gain+=(music*.0075f-bg_gain)*.005f;fx_gain+=(sfx*.0075f-fx_gain)*.005f;
  float l=0,rr=0;
  for(int j=0;j<VOICES;j++){
   Voice *v=&voices[j];
   if(!v->decoder||(!j&&last_pause))continue;
   if(v->pos>=v->len&&!refill(v))continue;
   int p=v->pos*2,q=v->pos+1<v->len?p+2:p;
   float f=v->phase/48000.f,g=j?fx_gain:bg_gain;
   l+=(v->pcm[p]+(v->pcm[q]-v->pcm[p])*f)*g;
   rr+=(v->pcm[p+1]+(v->pcm[q+1]-v->pcm[p+1])*f)*g;
   v->phase+=v->rate;
   if(v->phase>=48000){v->phase-=48000;v->pos++;}
  }
  dst[2*i]=limit_sample(l);dst[2*i+1]=limit_sample(rr);
 }
}

// HD front end driven by actual menu nametable and both password cursors.
static void rect11(int x,int y,int w,int h,uint32_t col){
 for(int j=y;j<y+h&&j<MH;j++)for(int i=x;i<x+w&&i<MW;i++)
  if(j>=0&&i>=0)hd_pixels[j*MW+i]=col;
}
static void glyph11(int ch,int x,int y,uint32_t color){
 if(ch<0||ch>=64)return;
 const uint8_t *src=media+512+MP*8+ch*20*24*4;
 for(int j=0;j<24;j++)for(int i=0;i<20;i++)
  if(src[(j*20+i)*4+3]>100)rect11(x+i,y+j,1,1,color);
}
static void word11(const char *s,int y,uint32_t col){
 int x=426-(int)strlen(s)*11;
 for(;*s;s++,x+=22)if(*s>='A'&&*s<='Z')glyph11(*s-'A'+10,x,y,col);
}
static void cursor11(int x,int y,int w,int h){
 for(int a=0;a<2;a++){
  rect11(x,y+a*(h-2),w,2,0xffffc348);rect11(x+a*(w-2),y,2,h,0xffffc348);
 }
}
static int menu11(void){
 if(!media||!hd_on||g_ram[29]!=1||g_ram[30]!=0)return 0;
 int mode=g_ram[31],story=mode>=9&&mode<=17,title=mode<=8,select=mode==22||mode==27;
 if(!story&&!title&&!select&&(mode<23||mode>26))return 0;
 memcpy(hd_pixels,media+512+4*MP*(title||select),MP*4);
 if(story){
  for(int y=4;y<=19;y++)for(int x=0;x<32;x++){
   int t=g_ppu_nt[1024+y*32+x];
   if(t<36)glyph11(t,426+(x-16)*22,16+y*19,y==4?0xff65eaff:0xffffffff);
  }
 }else if(title){
  word11("PUSH START BUTTON",300,0xffffffff);
 }else if(select){
  int index=menu_choice();
  for(int i=0;i<2;i++){
   int y=238+i*53;
   rect11(294,y,264,44,0xff05132c);
   if(index==i)cursor11(294,y,264,44);
   word11(i?"CONTINUE":"START",y+10,index==i?0xffffd75b:0xffc7f5ff);
  }
 }else{
  rect11(99,22,654,400,0xff040e22);rect11(99,22,654,3,0xff50dfff);
  word11("PASSWORD",45,0xff65eaff);
  for(int y=6;y<13;y++)for(int x=0;x<32;x++){
   int t=g_ppu_nt[y*32+x];if(t<64)glyph11(t,426+(x-16)*28,94+16*(y-8),0xffffffff);
  }
  for(int k=0;k<64;k++)glyph11(k,176+40*(k%13),187+44*(k/13),k<36?0xff93f2cd:0xff86c9ff);
  for(int i=0;i<256;i+=4)if(g_ppu_oam[i+1]==0x6e&&g_ppu_oam[i]<230){
   int x=g_ppu_oam[i+3]/8,y=(g_ppu_oam[i]+1)/8;
   if(y>=15)cursor11(170+20*(x-4),182+22*(y-15),32,34);
   else cursor11(423+(x-16)*28,91+16*(y-8),26,30);
  }
  if(mode==25)word11("CHECK PASSWORD",433,0xffffac69);
 }
 return 1;
}
