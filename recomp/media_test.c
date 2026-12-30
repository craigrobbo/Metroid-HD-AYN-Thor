extern unsigned hd_misses;
#define main other
#include "engine.c"
#undef main
int main(int argc,char**argv){
 int w,h;short pcm[8192];char err[256]={0};
 hd_load("assets/textures.bin");assert(media_open("assets/media11.bin"));
 int decoded=0;
 for(int i=1;i<96;i++)if(read32(media+4*i)){
  stb_vorbis *p=stream_open(i);assert(p);assert(stb_vorbis_get_samples_short_interleaved(p,2,pcm,8192)>0);stb_vorbis_close(p);decoded++;
 }
 printf("decoded %d cues\n",decoded);assert(decoded==45);
 assert(boot("user.nes"));
 int old=-2,oldmode=-1;
 int shot=0;int before=0,after=0;uint8_t*save=NULL;size_t len=0;
 for(int i=0;i<(argc>1?2400:860);i++){
  int pad=argc>1?0:(i==90||i==180?16:i==745?64:0);
  const uint32_t*pic=step(pad,&w,&h);int n=cyc_audio_read(pcm,4096);
  const uint8_t*r=cyc_cpu_ram();media_mix(pcm,n,100,100,r);
  if(cue!=old||(r[29]==1&&r[31]!=oldmode)){printf("tick %d mode %d:%d track %d %dx%d\n",i,r[29],r[31],cue,w,h);fflush(stdout);old=cue;oldmode=r[31];}
  if(argc>1){if(i>=6)assert(w==852&&h==480);continue;}
  if(i==40)assert(cue==11&&w==852);
  if(i==140)assert(menu_choice()==0&&w==852);
  if(i==300)assert(cue==8);
  if(i==720){assert(cue==7);assert(cyc_state_save(&save,&len,err,sizeof err));}
  if(i==745)before=tail;
  if(i==748){after=tail;for(int j=1;j<VOICES;j++)if(voices[j].id==45)shot=1;}
  if(i==821){
   assert(cyc_state_load(save,len,err,sizeof err));free(save);media_reset();cyc_presentation_sync();
   printf("restored track %d cell %d\n",track_for(cyc_cpu_ram()),met_render_cells()->cell_x[cyc_cpu_ram()[780]&1]);
   assert(track_for(cyc_cpu_ram())==7);
  }
 }
 if(argc==1){printf("shot=%d before=%d after=%d misses=%u\n",shot,before,after,hd_misses);assert(shot&&after>before);}
}
