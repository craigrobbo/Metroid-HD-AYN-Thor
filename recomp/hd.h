#pragma once
#include <stdint.h>
extern int hd_on,hd_ready;
extern uint32_t hd_pixels[852*480];
void hd_load(const char*path);
void hd_begin(int origin_x,int origin_y,int width);
void hd_background(int x,int y,int n,int fine,int row,int tile,int pal,uint8_t lo,uint8_t hi,const uint32_t*colors);
void hd_sprite(int x,int y,int row,int tile,int attr,int hud,int native_x,const uint8_t *opaque,uint8_t lo,uint8_t hi);
void hd_pose(int x,int y,int flip,int row,int pal,int behind,const uint8_t *opaque);
void hd_finish(void);
int hd_map(int x,int y,uint32_t *dst);
