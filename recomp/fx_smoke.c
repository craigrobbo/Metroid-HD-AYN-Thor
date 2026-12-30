// Standalone desktop test, excluded from the Android library.
#define main standard_smoke
#include "engine.c"
#undef main
int main(int argc,char **argv){
 hd_load("assets/textures.bin");
 assert(boot("user.nes"));
 int w,h;short pcm[4096];fx_options=argc>1?atoi(argv[1]):7;
 for(int i=0;i<870;i++){
  int pad=i<420?(i%90<4?16:0):i<680?0:i<695?1:i==730?32:i%40==20?64:0;
  if(i==682){
   size_t size;uint8_t *cart=(uint8_t*)cyc_cart_ram(&size);
   assert(cart&&size>0x87a);
   cart[0x879]=cart[0x87a]=50;
  }
  step(pad,&w,&h);cyc_audio_read(pcm,4096);
  if(i==770)assert(!fx_hits);
 }
 printf("fx %d hits %d shakes %d\n",fx_options,fx_hits,fx_kicks);
 assert(fx_hits==(fx_options?1:0)&&fx_kicks==((fx_options&SHAKE)?9:0));
}
