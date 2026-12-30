// Desktop harness. Measure levels only, without exporting audio.
#define main other
#include "engine.c"
#undef main
int main(int argc,char **argv){
 assert(argc==3);
 int music=atoi(argv[1]),sfx=atoi(argv[2]);
 assert(boot("user.nes"));
 hds_volume(music,sfx);
 int w,h;short pcm[4096];int peak[4]={0};
 for(int i=0;i<810;i++){
  int pad=i<420?(i%90<4?16:0):i==745?64:0;
  step(pad,&w,&h);int n=cyc_audio_read(pcm,4096);
  int phase=i<100?-1:i<180?0:i<700?-1:i<745?1:i<751?2:3;
  if(phase<0)continue;
  for(int k=0;k<n;k++)if(abs(pcm[k])>peak[phase])peak[phase]=abs(pcm[k]);
 }
 printf("music=%d sfx=%d title=%d idle=%d shot=%d after=%d\n",music,sfx,peak[0],peak[1],peak[2],peak[3]);
 fflush(stdout);
 if(!music){assert(!peak[0]&&!peak[1]);if(!sfx)assert(!peak[2]&&!peak[3]);else assert(peak[2]);}
 else assert(peak[0]&&peak[1]);
}
