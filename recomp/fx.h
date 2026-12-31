#pragma once
#include <stdint.h>
enum { LIGHT=1, SPARKS=2, SHAKE=4, ROOM=8 };
extern int fx_options;
void fx_reset(void);
void fx_begin(int ox,int oy,int area);
void fx_player(int x,int y);
void fx_sprite(int x,int y,int t,int attr);
void fx_finish(void);
#ifndef __ANDROID__
extern int fx_hits,fx_kicks;
#endif
void fx_tile(int x,int y,int t);
void fx_room(void);

extern int beam_strength;

void fx_heat(uint32_t*,int,int,const int*,int);
