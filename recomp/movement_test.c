// Exercise input edges, velocity, health and pipe visibility without game data.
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
 ram[0x49]=2;
 for(int i=0x728;i<=0x740;i+=8){
  ram[i+4]=1;assert(pipe_poll(i,0)==255);
  ram[i+4]=0;assert(pipe_poll(i,0)==0);
 }
}
