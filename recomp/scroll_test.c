#include "scroll.h"
#include <assert.h>
int main(void){
 // Brinstar, first rightward seam after boot, frames 898–900.
 assert(hds_scroll(1023,1022,512)==1022);
 assert(hds_scroll(1025,1535,512)==1023);
 assert(hds_scroll(1026,1025,512)==1025);
 for(int period=480;period<=512;period+=32){
  for(int step=-16;step<=16;step++){
   int cpu=2048,shown=cpu+step;
   assert(hds_scroll(cpu,shown,period)==shown);
   assert(hds_scroll(cpu,shown+period,period)==shown);
   assert(hds_scroll(cpu,shown-period,period)==shown);
  }
  assert(hds_scroll(1000,1000+period/2,period)==1000+period/2);
 }
}
