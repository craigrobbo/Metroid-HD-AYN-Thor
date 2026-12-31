// Exercise the bank handoff without a distributed ROM or save state.
#define main other
#include "engine.c"
#undef main
#include "cyc_presentation.h"
#include "hw_internal.h"
static uint32_t view[512*384];
int main(void){
 hd_load("assets/textures.bin");assert(boot("user.nes"));
 int w,h,switched=0,arrived=0,mapped=0;short pcm[4096];
 fx_options=15;shaft_fill_enabled=1;hds_weather=1;
 for(int i=0;i<2450;i++){
  uint8_t*r=(void*)cyc_cpu_ram();
  if(i==720){
   int x=22,y=11;MetWsCells*c=(MetWsCells*)met_render_cells();
   size_t n;uint8_t *ram=(void*)cyc_cart_ram(&n);
   const uint8_t*t=met_render_room_terrain(x,y);assert(t&&n>=1024);
   memcpy(ram,t,1024);memcpy(ppu.ciram,t,1024);
   c->cell_x[0]=x;c->cell_y[0]=y;r[80]=x;r[79]=y;
   r[0x320]=2;r[0x32f]=1;r[0x32e]=128;r[0x32d]=131;
   r[0x30e]=128;r[0x30d]=112;r[0x300]=9;
  }
  step(i<420&&i%90<4?16:i>1520&&i<1650?8:0,&w,&h);cyc_audio_read(pcm,4096);
  if(i>=720){
   assert(hd_ready);
   if(i==720)assert(shaft_rows[90]==2);
   if(i>=2210)assert(r[80]==22&&r[79]==11&&r[800]==1&&shaft_rows[90]==2);
   hds_field(view,1);
   if((r[116]&15)==1){
    switched=1;
    const MetWsCells*c=met_render_cells();int nt=r[0x30c]&1;
    if(r[30]==3&&r[800]==1&&r[79]==13){
     arrived=1;mapped|=hd_map(c->cell_x[nt],c->cell_y[nt],view);
    }
   }
  }
 }
 fprintf(stderr,"Norfair bank %d arrival %d terrain %d\n",switched,arrived,mapped);
 assert(switched&&arrived&&mapped);
}
