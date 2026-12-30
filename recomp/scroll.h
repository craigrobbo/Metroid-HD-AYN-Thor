#pragma once
// The CPU can recycle the outgoing nametable one update before the PPU
// finishes displaying it. Unwrap only a one-pair alias near the CPU camera.
// No frame history or smoothing: preserve real transitions and fine scroll.
static inline int hds_scroll(int cpu,int displayed,int period){
 int delta=displayed-cpu;
 if(delta>=period-16 && delta<=period+16)return displayed-period;
 if(delta<=16-period && delta>=-period-16)return displayed+period;
 return displayed;
}
