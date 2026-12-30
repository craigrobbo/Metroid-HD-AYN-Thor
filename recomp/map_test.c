#define main other
#include "engine.c"
#undef main
int main(void){
 hd_load("assets/textures.bin");assert(boot("user.nes"));
 int w,h;short pcm[4096];static uint32_t tile[128*120];
 int count=0,preload=0,old=0;
 for(int i=0;i<1200;i++){
  int pad=i<420?(i%90<4?16:0):i<690?0:1|((i%77<20)?128:0)|(i%16==1?64:0);
  hd_on=i<800||i>=860;
  step(pad,&w,&h);cyc_audio_read(pcm,4096);
  if(i<680||i%4)continue;
  const uint8_t *r=cyc_cpu_ram();int n=r[0x30c]&1;
  const MetWsCells*c=met_render_cells();
  int x=c->cell_x[n],y=c->cell_y[n];
  if(r[29]||r[30]!=3)continue;
  assert(!hd_map(x+1,y,tile)&&!hd_map(x,y-1,tile));
  if(x!=r[80]||y!=r[79]){assert(!hd_map(r[80],r[79],tile));preload++;}
  if(hd_map(x,y,tile)){count++;if(x!=old){printf("entered %d %d at %d\n",x,y,i);old=x;}}
 }
 printf("sampled %d blocked %d\n",count,preload);
 assert(count>95&&preload>25);
}
