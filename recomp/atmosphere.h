#include <math.h>
extern int hds_weather;
static void atmosphere(void){
 if(!hds_weather||g_ram[29]||g_ram[30]!=3)return;
 float t=(cyc_ring_frame%21600)*0.017453293f;
 if(!area&&camera_x<TUNNEL_X+320){
  int mist[852],drift[852];
  for(int x=0;x<852;x++){
   int wx=camera_x-85+x/2;
   int near=field_y/240==14?6*256-wx:0;
   mist[x]=(4+(near<=0?0:near>=768?14:near*14/768))*(256-mix_weight[x]);
   drift[x]=16*sinf(wx*.025f-t)+11*sinf(wx*.041f+2*t);
  }
  int layer[560];
  for(int i=0;i<560;i++){
   float v=i-40+field_y*2;
   layer[i]=100+52*sinf(v*.048f+t)+32*sinf(v*.074f-t);
  }
  for(int y=0;y<480;y++)for(int x=0;x<852;x++){
   int a=mist[x]*layer[y+40+drift[x]]*(160+y)>>24;
   uint32_t *d=hd_pixels+y*852+x;
   if(a)*d=blend(*d,0x00ffc28au|((unsigned)a<<24));
  }
 }
}
