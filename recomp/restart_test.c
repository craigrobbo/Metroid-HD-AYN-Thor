// Simulate lethal contact and continue through the password screen.
#define main old
#include "engine.c"
#undef main
int main(void){
 hd_load("assets/textures.bin");assert(boot("user.nes"));
 int w,h,death=0,menu=0,intro=0;short audio[4096];
 hds_easy=hds_modern=hds_weather=1;
 for(int i=0;i<2320;i++){
  uint8_t *r=(void*)cyc_cpu_ram();
  if(i==700){r[262]=0x10;r[263]=0;}
  int key=(i<420&&i%90<4)||(i>=1300&&i%80<4)?16:i>720&&i<1100?1:0;
  step(key,&w,&h);cyc_audio_read(audio,4096);
  if(i<700)continue;
  if(r[768]==7)death=1;
  if(death&&r[29]==1)menu=1;
  if(menu&&r[30]==8)intro=1;
  if(death&&!intro)assert(dying);
  if(intro&&r[30]==8)assert(dying);
 }
 assert(death&&menu&&intro&&!dying);
 puts("Death, menu, intro and restart checks passed");
}
