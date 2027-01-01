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
unsigned shaft_doors(int cx,int cy);
extern uint8_t shaft_rows[240];
extern int shaft_shift;
unsigned shaft_mask(int x,int y,int horizontal);
static inline int shaft_visible(int x,int y){
 // A moving shaft edge can cross the native viewport. Only the
 // widescreen margins may be hidden, and only beyond the moving wall.
 if((unsigned)x<256||(unsigned)(x-shaft_shift)<256)return 1;
 return (unsigned)y<240 && (shaft_rows[y]&(x<shaft_shift?2:1));
}
int hds_field(uint32_t *dst,int fill_tiles);
void hds_field_actors(uint32_t *dst,int rows);
void hds_field_sprite(uint32_t *dst,int rows,int x,int y,int tile,int attr);
extern int field_camera;
extern int shaft_fill_enabled;
void shaft_backdrop(uint32_t *out,int width,int height,int native_x0);
const uint32_t *terrain_colors(int wx,int pal,const uint32_t *live);

void hd_release(void);
int hds_rocket(uint32_t*,int,int,int,int,int,int,const uint8_t*,const uint8_t*);
