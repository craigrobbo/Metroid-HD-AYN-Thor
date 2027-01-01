// Exercise input edges, velocity, health and running morph without game data.
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>
static uint8_t ram[2048];
static uint8_t* cyc_cpu_ram(void){return ram;}
#include "movement.h"
int main(void){
 ram[30]=3;ram[263]=3;ram[769]=15;ram[781]=177;
 clear_motion(1);after_frame();assert(ram[263]==3);
 hds_easy=hds_modern=1;clear_motion(1);after_frame();
 assert(ram[263]==9&&ram[262]==0x90);
 ram[263]=3;after_frame();assert(ram[263]==3);
 assert(input_frame(4)==0&&hds_crouch&&ram[769]==11&&ram[781]==181);
 after_frame();assert(ram[781]==177&&ram[769]==15);
 assert(input_frame(4)==0&&hds_crouch);after_frame();
 input_frame(0);after_frame();assert(input_frame(4)==4&&!hds_crouch);
 for(int slot=0xd0;slot<=0xf0;slot+=16)for(int d=1;d<=3;d++)for(int facing=-1;facing<=1;facing+=2){
  ram[768]=d==3?2:0;hds_keys=d==3?0:d*1024;
  uint8_t *p=ram+768+slot;p[0]=4;input_frame(d==3?68:64);
  p[0]=slot==0xe0?11:1;p[9]=4*facing;p[13]=120;
  hds_fire(slot);after_frame();assert((int8_t)p[9]==(d==3?0:3*facing));
  assert((int8_t)p[8]==(d==3?4:d==1?3:-3));
 }
 hds_keys=3072;assert(input_frame(0)==8);
 ram[768]=1;hds_keys=512;assert(input_frame(1)==0);
 ram[768]=0;hds_keys=0;assert(input_frame(1)==4);
 clear_motion(0);assert(input_frame(128)==128);
 ram[768]=2;ram[776]=252;ram[0x312]=64;after_frame();assert(ram[0x312]==28);
 clear_motion(0);hds_keys=0;ram[768]=2;ram[776]=2;assert(input_frame(68)==64&&hds_aim==2);
 ram[768]=1;ram[776]=0;ram[788]=0;input_frame(69);assert(!hds_aim);
 ram[788]=24;input_frame(68);assert(hds_aim==2);
 // A pipe must lie inside [scroll,scroll+256) in Easy only.
 ram[0x49]=2;
 for(int nt=0;nt<2;nt++)for(int scroll=0;scroll<256;scroll++)for(int x=0;x<512;x++){
  ram[255]=nt;ram[253]=scroll;ram[0x72b]=x;ram[0x72c]=nt^(x>>8);
  hds_easy=0;assert(hds_read(0x728,7)==7);
  hds_easy=1;assert((hds_read(0x728,7)==7)==(x>=scroll&&x<scroll+256));
 }
 for(int aim=-1;aim<=1;aim+=2)for(int facing=-1;facing<=1;facing+=2){
  uint8_t*p=ram+976;p[0]=2;p[9]=4*facing;hds_aim=aim;hds_fire(208);hds_aim=0;
  int dx=0,dy=0;
  int wave[]={-7,-5,-1,1,5,7,7,5,1,-1,-5,-7};
  for(int i=0;i<12;i++){
   p[8]=wave[i];dx+=(int8_t)hds_read(985,p[9]);dy+=(int8_t)hds_read(984,p[8]);
  }
  assert(dx==36*facing&&dy==36*aim);
 }
}
