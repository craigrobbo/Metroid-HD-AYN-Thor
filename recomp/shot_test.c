// Desktop only. Exercise the stock projectile update in an open corridor.
#define main old
#include "engine.c"
#undef main
#include "cyc_presentation.h"
#include "shot_x.h"
int main(void){
 for(int cur=0;cur<2;cur++)for(int scroll=0;scroll<256;scroll++)
  for(int x=-85;x<341;x++){
   int pos=x+scroll;
   assert(shot_x(scroll,cur,cur^((pos+512)/256&1),pos&255)==x);
  }
 hd_load("assets/textures.bin");assert(boot("user.nes"));
 int w,h;short pcm[4096];fx_options=7;
 int beam=0,missile=0;
 for(int i=0;i<1060;i++){
  if(i==682){
   size_t size;uint8_t *m=(void*)cyc_cart_ram(&size);
   assert(m&&size>0x87a);m[0x878]=4;m[0x879]=m[0x87a]=50;
  }
  int key=i<420?(i%90<4?16:0):i<680?0:i<695?1:i==820?32:i==710||i==835||i==970?64:0;
  step(key,&w,&h);cyc_audio_read(pcm,4096);
  const uint8_t *r=cyc_cpu_ram();
  for(int j=0;j<3;j++){
   const uint8_t *p=r+0x3d0+16*j;
   int x=shot_x(r[0xfd],r[0xff],p[12],p[14]);
   if(*p==1&&x>beam)beam=x;
   if(*p==11&&x>missile)missile=x;
  }
 }
 printf("Furthest beam %d missile %d\n",beam,missile);
 assert(beam>=330&&beam<=341&&missile>=330&&missile<=341);
}
