#define main other
#include "engine.c"
#undef main
#include "cyc_presentation.h"
static uint32_t buf[426*240],sky[852*480];
int main(){
 hd_load("assets/textures.bin");assert(boot("user.nes"));int w,h;short pcm[4096];
 for(int i=0;i<760;i++){
 step(i==90||i==180?16:0,&w,&h);cyc_audio_read(pcm,4096);}
 assert(hd_ready);fx_options=0;
 uint8_t*r=(uint8_t*)cyc_cpu_ram();r[0x49]=0;
 for(int hd=0;hd<=1;hd++){
  hd_on=hd;hd_ready=0;assert(met_render_frame(buf,426,240,85,NULL,NULL));
  int leaks=0,hud=0;
  memcpy(sky,hd_pixels,sizeof sky);
  int ox,oy,hor;assert(met_render_camera(&ox,&oy,&hor));assert(!hor);
  hd_begin(ox,oy,426);
  for(int y=0;y<240;y++)for(int x=0;x<426;x++)if(x<85||x>=341){
    int idx=2*y*852+2*x;
    int diff=hd?sky[idx]!=hd_pixels[idx]:buf[y*426+x]!=g_nes_palette[g_ppu_pal[0]&63];
    if(diff){if(y<56&&x<85)hud++;else leaks++;}
  }
  printf("shaft hd=%d leaks=%d hud=%d origin=%d,%d\n",hd,leaks,hud,ox,oy);fflush(stdout);
  assert(!leaks&&hud);
 }
 hd_begin(7*256,7*240,426);memcpy(sky,hd_pixels,sizeof sky);
 r[80]=8;r[0x4d]^=1;hd_begin(7*256,7*240,426);assert(!memcmp(sky,hd_pixels,sizeof sky));
 hd_begin(13*256,7*240,426);assert(memcmp(sky,hd_pixels,sizeof sky));
 puts("background passed");
}
