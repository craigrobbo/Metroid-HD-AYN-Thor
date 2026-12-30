// Included by the cycle APU after the hardware mixer tables are defined.
// Local playback settings only. Never change APU registers or game RAM.
#include "metroid_ram.h"
static int music_target=100,sfx_target=100;
static float music_gain=1,sfx_gain=1;
static int mix_steps;
void hds_volume(int music,int sfx){
 if(music<0||music>100||sfx<0||sfx>100)return;
 if(music_target==music&&sfx_target==sfx)return;
 music_target=music;sfx_target=sfx;mix_steps=240;
 audio.level_dirty=1;
}
static inline void hds_ramp(void){
 if(!mix_steps)return;
 music_gain+=(music_target*.01f-music_gain)/mix_steps;
 sfx_gain+=(sfx_target*.01f-sfx_gain)/mix_steps;
 --mix_steps;
 audio.level_dirty=1;
}
static inline double hds_mix(const uint8_t *v){
 float full=audio.pulse_mix[v[0]+v[1]]+audio.tnd_mix[3*v[2]+2*v[3]+v[4]];
 if(music_gain==sfx_gain)return full*music_gain;
 // The noise channel can play a footstep with only the continuation flag set.
 const uint8_t *r=hw.ram;
 int pause=r[MET_SFXPaused]||r[MET_PauseSFXStatus];
 int a=pause||r[MET_SQ1UsedBySFX]||r[MET_SFXSQ1ContFlags];
 int b=pause||r[MET_SQ2UsedBySFX]||r[MET_SFXSQ2ContFlags];
 int t=pause||r[MET_TriUsedBySFX]||r[MET_SFXTriContFlags];
 int n=pause||r[MET_NoiseUsedBySFX]||r[MET_SFXNoiseContFlags];
 // Interpolate between an isolated bus and the original nonlinear mix.
 // Equal gains keep native balance. Zero gain fully removes the other bus.
 int effects=sfx_gain>music_gain;
 int pulses=(a==effects?v[0]:0)+(b==effects?v[1]:0);
 int tnd=(t==effects?3*v[2]:0)+(n==effects?2*v[3]:0)+(effects?v[4]:0);
 float solo=audio.pulse_mix[pulses]+audio.tnd_mix[tnd];
 return effects?music_gain*full+(sfx_gain-music_gain)*solo:
                sfx_gain*full+(music_gain-sfx_gain)*solo;
}
