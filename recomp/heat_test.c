#define main old
#include "engine.c"
#undef main
static uint32_t still[852*480],first[852*480];
static void scene(int lava,int tick){
 cyc_ring_frame=tick;
 fx_begin(100,100,1);
 memcpy(hd_pixels,still,sizeof still);
 if(lava)for(int x=96;x<576;x+=16)fx_tile(x,400,0xba);
 fx_room();
}
int main(void){
 for(int i=0;i<852*480;i++)still[i]=i%2?0xff000000:0xffffffff;
 fx_options=0;hds_weather=1;
 scene(0,0);assert(!memcmp(still,hd_pixels,sizeof still));
 scene(1,0);memcpy(first,hd_pixels,sizeof first);
 scene(1,30);assert(memcmp(first,hd_pixels,sizeof first));
 int peak=0;
 for(int y=0;y<480;y++)for(int x=0;x<852;x++){
  int i=y*852+x,delta=abs((int)(hd_pixels[i]&255)-(int)(still[i]&255));
  if(x<49||x>=623||y>=400)assert(!delta);
  if(delta>peak)peak=delta;
 }
 assert(peak>0&&peak<=255);
 // A pool confined to the widescreen margin still distorts its air.
 fx_begin(100,100,1);memcpy(hd_pixels,still,sizeof still);
 fx_tile(16,410,0xf0);fx_room();
 assert(memcmp(still,hd_pixels,sizeof still));
 hds_weather=0;scene(1,0);assert(!memcmp(still,hd_pixels,sizeof still));
 printf("Stationary lava peak %d/256. Dry room, outside plume and disabled unchanged.\n",peak);
}
