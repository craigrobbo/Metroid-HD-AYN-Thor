#define main old
#include "engine.c"
#undef main
int main(void){
 hd_load("assets/textures.bin");hd_release();hd_load("assets/textures.bin");
 assert(boot("user.nes"));
 int w,h;short pcm[4096];
 for(int i=0;i<760;i++){
  step(i<420&&i%90<4?16:0,&w,&h);cyc_audio_read(pcm,4096);
  if(i<700)continue;
  size_t n;uint8_t*m=(void*)cyc_cart_ram(&n),*r=(void*)cyc_cpu_ram();
  assert(n>0x87a&&hd_ready);
  if(i==700){assists=3;gear_mask=255;gear_value=127;}
  if(i==710){
   assert(m[0x878]==127&&m[0x879]==5&&r[262]==0x90&&r[263]==9);
   gear_mask=192;gear_value=128;assists=0;
  }
  if(i==720){
   assert(m[0x878]==191&&m[0x879]==0);
   gear_mask=255;gear_value=0;m[0x87a]=15;assists=2;
  }
  if(i==730)assert(m[0x878]==0&&m[0x879]==15);
 }
 puts("Assist and texture reload checks passed");
}
