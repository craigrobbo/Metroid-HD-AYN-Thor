#include "hd.h"
#include "fx.h"
#include "cyc_core.h"
#include "cyc_presentation.h"
#include "cyc_ring.h"
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
typedef struct {uint8_t bank,tile,flip,phase;uint32_t pal;uint16_t period,start;uint32_t id;} Entry;
static const Entry *table;
static const uint32_t *tiles,*wall;
static int first[256],next[65536];
static int area,sx,sy,camera_x;
static const uint32_t* lookup[3][4][4][256];
static const uint32_t empty;
int hd_on,hd_ready;
uint8_t shaft_rows[240];
#ifndef __ANDROID__
unsigned hd_misses,hd_poses;
#endif
uint32_t hd_pixels[852*480];
#define PANEL (1536*1440)
static const void *mapped_pack;
static size_t mapped_size;
void hd_release(void){
 if(mapped_pack)munmap((void*)mapped_pack,mapped_size);
 mapped_pack=NULL;table=NULL;tiles=wall=NULL;hd_ready=0;
}
void hd_load(const char *path){
 if(table)return;
 int f=open(path,O_RDONLY);struct stat st;
 if(f<0)return;
 if(fstat(f,&st)||st.st_size<12||st.st_size>128*1024*1024){close(f);return;}
 const uint32_t *p=mmap(NULL,st.st_size,PROT_READ,MAP_PRIVATE,f,0);close(f);
 if(p==MAP_FAILED)return;
 unsigned count=p[1],images=p[2];
 if(memcmp(p,"HDS4",4)||count>65535||images>60000||12+count*sizeof(Entry)+images*1024+6*PANEL*4+4*800*640*4+4*8*24*24*4!=st.st_size){
  munmap((void*)p,st.st_size);return;
 }
 mapped_pack=p;mapped_size=st.st_size;
 table=(const Entry*)(p+3);tiles=(const uint32_t*)(table+count);
 wall=tiles+images*256;
 memset(first,255,sizeof first);
 for(int i=(int)count-1;i>=0;i--){
  if(table[i].id>=images)continue;
  unsigned t=table[i].tile;next[i]=first[t];first[t]=i;
 }
 hd_on=1;
}
static uint32_t color(uint32_t c){return (c&0xff00ff00)|((c>>16)&255)|((c&255)<<16);}
// Brinstar's only east-west crossing is the tunnel in cell (12,7).
// Keep palette changes local to the terrain. Leave fades and sprites live.
enum { TUNNEL_X=12*256+128 };
static int split;
static uint32_t terrain[2][4][4];
static const uint32_t keys[2][4]={
 {0x0f22121c,0x0f22121c,0x0f271107,0x0f22121c},
 {0x0f201000,0x0f281917,0x0f271107,0x0f281617}
};
static void tunnel_begin(void){
 split=0;
 if(area||g_ram[29]||g_ram[30]!=3||g_ppu_pal[0]!=15)return;
 int side=g_ppu_pal[13]==0x28;
 for(int p=0;p<4;p++)for(int i=1;i<4;i++)
  if(g_ppu_pal[p*4+i]!=((keys[side][p]>>(8*(3-i)))&63))return;
 split=1;
 for(int k=0;k<2;k++)for(int p=0;p<4;p++)for(int i=0;i<4;i++)
  terrain[k][p][i]=g_nes_palette[(keys[k][p]>>(8*(3-i)))&63];
}
const uint32_t *terrain_colors(int wx,int pal,const uint32_t *live){
 return split?terrain[wx>=TUNNEL_X][pal]:live;
}
static inline uint32_t terrain_pixel(int wx,int pal,int ci){
 return split?terrain[wx>=TUNNEL_X][pal][ci]:g_nes_palette[g_ppu_pal[ci?pal*4+ci:0]&63];
}
static const uint32_t *find_tile(int sp,int pal,int t,int flip,int wx){
 int east=!sp&&split&&wx>=TUNNEL_X;
 const uint32_t **ptr=&lookup[east?2:sp][pal][flip][t];
 if(*ptr)return *ptr==&empty?NULL:*ptr;
 int i=pal*4+sp*16;
 uint32_t key=(sp?0xff000000u:((uint32_t)g_ppu_pal[0]<<24))|
   (g_ppu_pal[i+1]<<16)|(g_ppu_pal[i+2]<<8)|g_ppu_pal[i+3];
 if(!sp&&split)key=keys[east][pal];
 // Pickups use the same artwork while the NES flashes palette slots.
 if(sp&&(t==0x7d||t==0x7e||t==0x8d||t==0x8e))key=0xff152138u;
 int bank=(area==2?3:area==3?2:area)*6+(sp?2:4);
 int phase=g_ram[0x308]>=0xfc?1:g_ram[0x308]?3:2;
 int winner=-1,score=-1;
 for(int j=first[t];j>=0;j=next[j]){
  const Entry *e=table+j;
  if(e->pal!=key||e->flip!=flip||(e->bank!=bank&&!(sp&&e->bank==255)))continue;
  if(e->phase&&e->phase!=phase)continue;
  int v=e->period&&e->start>cyc_ring_frame%e->period?0:e->start+1;
  if(v>score){score=v;winner=j;}
 }
 *ptr=winner>=0?tiles+256*table[winner].id:&empty;
 return winner<0?NULL:*ptr;
}
static inline uint32_t blend(uint32_t bg,uint32_t fg){
 unsigned a=fg>>24;
 if(a==255)return color(fg);
 if(!a)return bg;
 uint32_t rgb=color(fg);
 return 0xff000000u|((((rgb&0xff00ff)*a+(bg&0xff00ff)*(256-a))>>8)&0xff00ff)|
    ((((rgb&0xff00)*a+(bg&0xff00)*(256-a))>>8)&0xff00);
}
static inline void put(uint32_t*d,const uint32_t *art,int u,int v,uint32_t fallback){
 if(!art){d[0]=d[1]=d[852]=d[853]=fallback;return;}
 const uint32_t *s=art+(v&15)*16+(u&15);
 d[0]=blend(d[0],s[0]);d[1]=blend(d[1],s[1]);
 d[852]=blend(d[852],s[16]);d[853]=blend(d[853],s[17]);
}
// Composite the game HUD last so explosions never move the energy readout.
typedef struct {int x,y,row,t,attr;uint8_t lo,hi;} HudLine;
static HudLine hudlines[1024];
static int nhud;
static int field_x,field_y;
// Save tile references before effects, HUD and actors are composited.
// Two 8px tile rows form the last complete 16px course of blocks.
typedef struct {uint8_t tile,palette,valid;} EdgeTile;
static EdgeTile edge_tiles[2][33];
// Screen positions share a world-space, smoothstep blend. The artwork
// still scrolls at its normal parallax rate beneath this fixed boundary.
static unsigned short mix_weight[852];
static inline uint32_t cave(int index,int screen){
 if(area)return color(wall[area*PANEL+index]);
 unsigned w=mix_weight[screen];
 if(!w)return color(wall[index]);
 if(w==256)return color(wall[5*PANEL+index]);
 uint32_t a=wall[index],b=wall[5*PANEL+index];
 return color(0xff000000u|((((a&0xff00ff)*(256-w)+(b&0xff00ff)*w)>>8)&0xff00ff)|
              ((((a&0xff00)*(256-w)+(b&0xff00)*w)>>8)&0xff00));
}
int field_camera;
void hd_begin(int ox,int oy,int width){
 memset(edge_tiles,0,sizeof edge_tiles);
 field_camera=width==426;field_x=ox;field_y=oy;
 area=g_ram[0x74]&15;
 tunnel_begin();
 if(!hd_on||!table||width!=426||area>4)return;
 hd_ready=1;camera_x=ox;nhud=0;
 memset(lookup,0,sizeof lookup);
 if(!area)for(int i=0;i<852;i++){
  int d=2*(ox-85-TUNNEL_X)+i+256;
  mix_weight[i]=d<=0?0:d>=512?256:(d*d*(1536-2*d)+262144)>>19;
 }
 sx=((ox-85)%768+768)%768;sy=(oy%720+720)%720;
 for(int y=0;y<480;y++){
  int row=(sy+y)*1536,x=sx;
  for(int i=0;i<852;i++){
   hd_pixels[y*852+i]=cave(row+x++,i);
   if(x==1536)x=768;
  }
 }
 fx_begin(ox,oy,area);
}
void hd_background(int x,int y,int n,int fine,int row,int t,int pal,uint8_t lo,uint8_t hi,const uint32_t *colors){
 if(field_camera&&x>=85&&x<341&&(y==224||y==232)&&!row){
  int col=(x-85+(field_x&7))/8;
  edge_tiles[(y-224)/8][col]=(EdgeTile){t,pal,1};
 }
 if(!hd_ready||t==255)return;
 if((!row||y==0)&&(!fine||x==0))fx_tile(2*(x-fine),2*(y-row),t);
 const uint32_t *art=find_tile(0,pal,t,0,field_x+x-85);
 for(int i=0;i<n;i++){
  int shift=7-fine-i,v=((lo>>shift)&1)|(((hi>>shift)&1)<<1);
  if(art||v)put(hd_pixels+2*(y*852+x+i),art,(fine+i)*2,row*2,colors[v]);
 }
}
void hd_sprite(int x,int y,int row,int t,int attr,int hud,int native_x,const uint8_t *opaque,uint8_t lo,uint8_t hi){
 if(!hd_ready)return;
 // A stale priority tile in the spawn packet can flash high above the
 // materialisation effect. Restrict the guard to its exact bank and pattern.
 if(!hud&&area==0&&g_ram[30]==3&&y==36&&t==0x14&&attr==0x20&&
    g_ppu_pal[17]==0x16&&g_ppu_pal[18]==0x19&&g_ppu_pal[19]==0x27)return;
 if(hud==1&&fx_options&&nhud<1024){
  hudlines[nhud++]=(HudLine){x,y,row,t,attr,lo,hi};return;
 }
 if(!hud&&row==0)fx_sprite(x,y,t,attr);
 int pal=attr&3;
 const uint32_t *art=hud?NULL:find_tile(1,pal,t,attr>>6,0);
#ifndef __ANDROID__
 if(!hud&&!art&&row==0&&x>=-7&&x<426)hd_misses++;
#endif
 for(int i=0;i<8;i++){
  int px=x+i;
  if(!hud&&!shaft_visible(native_x+i,y))continue;
  if(px<0||px>=426||((attr&32)&&opaque&&opaque[y*426+px]))continue;
  if(!hud&&native_x+i>=0&&native_x+i<8&&!(g_ppumask&4))continue;
  int bit=(attr&64)?i:7-i,v=((lo>>bit)&1)|(((hi>>bit)&1)<<1);
  if(!art&&!v)continue;
  uint32_t *d=hd_pixels+2*(y*852+px);
  if(!art)put(d,NULL,0,0,g_nes_palette[g_ppu_pal[16+4*pal+v]&63]);
  else for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
   int u=(7-bit)*2+((attr&64)?1-dx:dx),r=row*2+((attr&128)?1-dy:dy);
   d[dy*852+dx]=blend(d[dy*852+dx],art[r*16+u]);
  }
 }
}

#include "stance.h"
void hd_pose(int x,int y,int flip,int row,int pal,int behind,const uint8_t *opaque){
 if(!hd_ready)return;
#ifndef __ANDROID__
 hd_poses++;
#endif
 size_t size=0;const uint8_t *ram=cyc_cart_ram(&size);
 int suit=(ram&&size>0x878&&(ram[0x878]&32))?2:0;
 if(g_ppu_pal[18+4*pal]==0x2c)suit++;
 if(row==12){
  y+=flip?-2:2;
  static int phase,prev_x,direction;
  static uint64_t prior;
  int wx=camera_x+x-85;
  if(prior+1!=cyc_ring_frame||abs(wx-prev_x)>8){phase=0;direction=1;}
  else if(prior!=cyc_ring_frame){
   int dx=wx-prev_x;
   if(dx)direction=dx>0?1:-1;
   phase=(phase+256-(dx?dx*4:direction))%64;
  }
  prev_x=wx;prior=cyc_ring_frame;
  const uint32_t *src=wall+6*PANEL+4*800*640+(suit*8+phase/8)*24*24;
  fx_player(2*x+16,2*y+20);
  for(int j=0;j<24;j++)for(int i=0;i<24;i++){
   int px=2*x+4+i,py=2*y+8+j;
   if((unsigned)px>=852||(unsigned)py>=480)continue;
   if(behind&&opaque[(py/2)*426+px/2])continue;
   uint32_t *dst=hd_pixels+py*852+px;
   *dst=blend(*dst,src[j*24+i]);
  }
  return;
 }
 // The standing and airborne strips have 16 extra texels of padding
 // behind the muzzle. Keep the body centred over the same world point.
 fx_player(2*x+32,2*y+32);
 if(hds_crouch||hds_aim){stance(row,x+(flip?8:-8),y-(hds_crouch?4:0),flip,suit,behind,opaque);return;}
 int world=camera_x+x-85;
 // Against a wall the cartridge briefly presents a running shot while
 // standing still. Keep the standing cannon on those stationary frames.
 static int last_world,last_row,last_flip;
 static uint64_t last_frame;
 if(row==3&&last_row==2&&last_flip==flip&&world==last_world&&
    last_frame+1==cyc_ring_frame)row=2;
 last_world=world;last_row=row;last_flip=flip;last_frame=cyc_ring_frame;
 if(row==2||(row>=4&&row<10))x+=flip?8:-8;
 if(row>=4&&row<10)row+=g_ram[0x308]>=0xfc?0:g_ram[0x308]?2:1;
 int frame=((cyc_ring_frame%35)*2+1)/7;
 // Use distance travelled for the gait. Firing and aiming share the
 // same stride and a stationary player cannot cycle through running legs.
 if(row==1||row==3||row==11){
  int distance=flip?world:-world;
  frame=((distance%50+50)%50)/5;
 }
 int height=row>=10?80:64;
 int offset=row>=10?640+(row-10)*80:row*64;
 if(row>=10)y-=8;
 const uint32_t *src=wall+6*PANEL+(suit*800+offset)*640+frame*64;
 for(int j=0;j<height;j++){
  int py=2*y+j;if(py<0||py>=480)continue;
  for(int i=0;i<64;i++){
   int px=2*x+i;if(px<0||px>=852)continue;
   if(behind&&opaque[(py/2)*426+px/2])continue;
   uint32_t *dst=hd_pixels+py*852+px;
   *dst=blend(*dst,src[j*640+(flip?63-i:i)]);
  }
 }
}

#include "atmosphere.h"
// During bank changes the PPU blanks for several frames. Use shaft
// scroll distance for a symmetric fade on either side of the handoff.
static void lift_fade(uint32_t *image,int n){
 if(g_ram[768]!=9||g_ram[800]<3||g_ram[800]>8)return;
 int phase=g_ram[800],sy=g_ram[252];
 int progress=(g_ram[815]&0x80)?(240-sy)%240:sy;
 int d=phase<=4?(phase==4&&!progress?0:240-progress):phase==8?progress:0;
 if(d>=48)return;
 int k=d*d*(144-2*d)/432;
 for(int i=0;i<n;i++){
  uint32_t a=image[i];
  image[i]=0xff000000u|(((a&0xff00ff)*k>>8)&0xff00ff)|(((a&0xff00)*k>>8)&0xff00);
 }
}
void hd_finish(void){
 if(!hd_ready){fx_reset();return;}
 atmosphere();
 if(!fx_options){fx_reset();lift_fade(hd_pixels,852*480);return;}
 fx_finish();
 for(int i=0;i<nhud;i++){
  HudLine u=hudlines[i];hd_sprite(u.x,u.y,u.row,u.t,u.attr,2,0,NULL,u.lo,u.hi);
 }
 lift_fade(hd_pixels,852*480);
}

#include "metroid_ws.h"
// Only rasterize the occupied room. Never sample the composed picture,
// neighboring rooms, actor sprites, transient light, or the top HUD.
int hd_map(int x,int y,uint32_t *dst){
 if((unsigned)x>=32||(unsigned)y>=32||met_render_cells()->cell_x[g_ram[0x30c]&1]!=x||
    met_render_cells()->cell_y[g_ram[0x30c]&1]!=y||
    g_ram[29]||g_ram[30]!=3||(g_ram[0x74]&15)>4||!(g_ppumask&8))return 0;
 const uint8_t *src=met_render_room_terrain(x,y);
 if(!src)return 0;
 int base=(g_ppuctrl&16)?4096:0,solid=0;
 for(int j=0;j<30;j++)for(int i=0;i<32;i++){
  int t=src[j*32+i],a=src[960+(j/4)*8+i/4];
  int pal=(a>>((j&2)*2+(i&2)))&3;
  const uint32_t *art=hd_ready&&t!=255?find_tile(0,pal,t,0,x*256+i*8):NULL;
  const uint8_t *bits=g_chr_ram+base+t*16;
  for(int v=0;v<4;v++)for(int u=0;u<4;u++){
   uint32_t best=0xff010512;int peak=0;
   if(t!=255)for(int dy=0;dy<2;dy++)for(int dx=0;dx<2;dx++){
    int r=v*2+dy,k=7-u*2-dx;
    int ci=((bits[r]>>k)&1)|(((bits[r+8]>>k)&1)<<1);
    uint32_t c=art?blend(0xff010512,art[(r*2+1)*16+(7-k)*2+1]):
     ci?terrain_pixel(x*256+i*8,pal,ci):0xff010512;
    int light=((c>>16)&255)+2*((c>>8)&255)+(c&255);
    if(light>peak){peak=light;best=c;}
   }
   if(peak>90)solid++;
   dst[(j*4+v)*128+i*4+u]=best|0xff000000;
  }
 }
 return solid>10;
}

// A centred 256 x 192 continuation below the top viewport, at 2x scale.
static uint8_t field_solid[192][256];
void hds_field_sprite(uint32_t *dst,int rows,int x,int y,int tile,int attr){
 const uint32_t *art=hd_ready?find_tile(1,attr&3,tile,attr>>6,0):NULL;
 const uint8_t *bits=g_chr_ram+((g_ppuctrl&8)?4096:0)+tile*16;
 for(int j=0;j<8;j++)for(int i=0;i<8;i++){
  int px=x+i,py=y+j;
  if((unsigned)px>=256||py<0||py>=rows||((attr&32)&&field_solid[py][px]))continue;
  int u=(attr&64)?7-i:i,v=(attr&128)?7-j:j;
  int ci=((bits[v]>>(7-u))&1)|(((bits[v+8]>>(7-u))&1)<<1);
  for(int b=0;b<2;b++)for(int a=0;a<2;a++){
   uint32_t *d=dst+(py*2+b)*512+px*2+a;
   if(art)*d=blend(*d,art[(2*v+(attr&128?1-b:b))*16+2*u+(attr&64?1-a:a)]);
   else if(ci)*d=g_nes_palette[g_ppu_pal[16+4*(attr&3)+ci]&63];
  }
 }
}
// Map cells share room numbers across areas. Use the same boundaries as
// Nav.area so we never decode a different area's room with the active bank.
static int field_zone(int x,int y){
 if(x<=12){
  if(y==18&&(x==6||x==7))return 0; // Brinstar approach and Kraid lift
  if((y>=16&&!(x==6&&y<=17))||y>=18)return 2;
  if((y>=7&&y<=11&&x<=10)||(x<=3&&y<=6))return 4;
  return 0;
 }
 if(y>=24||(y>=22&&x>=24&&x<=25))return 3;
 if(y>=13||(x>=24&&y>=9)||(x==22&&y==12))return 1;
 return 0;
}
static const uint8_t *field_next(int x,int y){
 if((unsigned)x>=32||y<1||y>=32)return NULL;
 if(field_zone(x,y)!=field_zone(x,y-1))return NULL;
 return met_render_room_terrain(x,y);
}
// Rearrange complete 16x16 blocks only inside a continuous run of floor.
// Keep the seam, empty columns and isolated details in their original places.
typedef struct {uint8_t block[16];} FillCourse;
static unsigned fill_pick(unsigned *state){
 unsigned v=*state;v^=v<<13;v^=v>>17;v^=v<<5;
 return *state=v;
}
// Preserve the body below a liquid surface, including alternate area tiles.
static int liquid_body(int tile){
 if(tile==0xf0||tile==0xf1)return 0xf1;
 if((area==1||area==4)&&(tile==0xba||tile==0xbb))return 0xbb;
 if(area==4&&tile==0x66)return tile;
 return -1;
}
static int wet_block(const uint8_t *p){
 return liquid_body(p[0])>=0||liquid_body(p[1])>=0||
        liquid_body(p[32])>=0||liquid_body(p[33])>=0;
}
static int tile_palette(const uint8_t *s,int tx,int ty){
 return (s[960+(ty/4)*8+tx/4]>>((ty&2)*2+(tx&2)))&3;
}
int shaft_fill_enabled,shaft_shift;
// A door scroll changes axis before the shaft has left the viewport.
// Require a walled vertical opening to distinguish it from the corridor.
static int shaft_open(int x,int y){
 if((unsigned)x>=32||(unsigned)y>=32)return 0;
 const uint8_t *s=met_render_room_terrain(x,y);
 if(!s)return 0;
 for(int row=0;row<=928;row+=928){
  if(s[row]==255||s[row+31]==255)continue;
  int gap=0;
  for(int i=4;i<28;i++){
   gap=s[row+i]==255?gap+1:0;
   if(gap>=8)return 1;
  }
 }
 return 0;
}
// The elevator's open pit has no outer walls. Identify the paired
// guide rails at either end even while the active actor changes rooms.
static int lift_rails(int x,int y){
 if((unsigned)x>=32||(unsigned)y>=32)return 0;
 const uint8_t *s=met_render_room_terrain(x,y);
 if(!s)return 0;
 for(int row=0;row<=28;row+=28){
  const uint8_t *p=s+32*row;
  if(p[14]==0xa4&&p[17]==0xa5&&p[15]==255&&p[16]==255)return 1;
 }
 return 0;
}
unsigned shaft_mask(int x,int y,int horizontal){
 // Arrival switches to horizontal before leaving the elevator cell.
 // Preserve its door mask until the next doorway starts scrolling.
 if(!horizontal||(g_ram[800]==1&&!g_ram[0x56]&&!shaft_shift&&
     g_ram[80]==x&&g_ram[79]==y&&
     met_render_cells()->cell_x[g_ram[0x32c]&1]==x&&met_render_cells()->cell_y[g_ram[0x32c]&1]==y&&
     ((g_ram[0x30c]^g_ram[0x32c])&1)==0))return shaft_doors(x,y);
 if(abs(shaft_shift)>=85)return 3;
 if(!lift_rails(x,y)&&(!g_ram[0x56]||!shaft_open(x,y)))return 3;
 unsigned doors=shaft_doors(x,y);
 // Always protect the side facing the moving viewport.
 return doors?(doors|(shaft_shift<0?1:shaft_shift>0?2:0)):3;
}
// Only the immediately preceding cell can supply a synthetic pool.
static const uint8_t *pool_above(int x,int y,int left){
 int adj=x+(left?-1:1);
 if(!y||(unsigned)adj>=32||field_zone(x,y)!=field_zone(x,y-1)||
    !(shaft_doors(x,y-1)&(left?2:1)))return NULL;
 return met_render_room_terrain(adj,y-1);
}
// Offset the repeating speckles inside liquid body tiles. Use fixed
// world coordinates so the offsets survive scroll, reversals and animation.
static unsigned pool_offset(int tx,int ty){
 unsigned seed=1u+(unsigned)tx+1024u*(unsigned)ty;
 fill_pick(&seed);
 return fill_pick(&seed);
}
static inline uint32_t pool_texel(const uint32_t *art,int u,int v,unsigned offset){
 return art[((v+(offset>>4))&15)*16+((u+offset)&15)];
}
static void fill_course(FillCourse *out,const uint8_t *src,int cx,int cy,int row){
 unsigned seed=1u+((unsigned)area*1024+cy*32+cx)*16+row;
 fill_pick(&seed);
 for(int b=0;b<16;b++){
  out->block[b]=b;
  if(row)fill_pick(&seed); // Keep the established block order.
 }
 if(!row||!src)return;
 int start=0;
 for(int b=0;b<=16;b++){
  const uint8_t *p=src+896+2*b;
  if(b<16&&!wet_block(p)&&p[0]!=255&&p[1]!=255&&p[32]!=255&&p[33]!=255)continue;
  for(int end=b-1;end>start;end--){
   int k=start+fill_pick(&seed)%(end-start+1);
   uint8_t tmp=out->block[end];out->block[end]=out->block[k];out->block[k]=tmp;
  }
  start=b+1;
 }
}

// Both views resolve the same empty world cell below a connected room.
// Each column keeps its floor for several courses, then becomes shaft rock.
typedef struct {
 const uint8_t *wall;
 int col,lift;
 uint8_t depth[16],donor[15][16];
} Underpass;
// Depth in complete blocks, measured outwards from either lift wall.
static const uint8_t lift_depth[16]={1,2,2,3,3,4,6,9,12,15,15,15,15,15,15,15};
static const uint8_t *descending_lift(int x,int y){
 // A bare rail cell sits above the lower landing. It has the same
 // bottom tiles as the entrance, but no door or platform to extend.
 if(y<0||field_zone(x,y)!=area||!shaft_doors(x,y))return NULL;
 const uint8_t *s=met_render_room_terrain(x,y);
 return s&&s[896+14]==0xa4&&s[896+17]==0xa5&&s[896+15]==255&&s[896+16]==255?s:NULL;
}
static void underpass_init(Underpass *join,int cx,int cy,int right){
 int adj=cx+(right?1:-1);
 if(cy<1||cy>=32||(unsigned)adj>=32||field_zone(adj,cy-1)!=field_zone(cx,cy-1)||
    !(shaft_doors(cx,cy-1)&(right?1:2))||!(shaft_doors(adj,cy-1)&(right?2:1)))return;
 // A descending lift can cross an area boundary immediately below
 // the doorway. Only read the floor and rails in the upper bank.
 if(descending_lift(adj,cy-1)){
  join->lift=1;
  for(int d=0;d<16;d++)join->depth[right?15-d:d]=lift_depth[d];
  return;
 }
 if(!shaft_open(adj,cy-1)||(shaft_doors(adj,cy)&(right?2:1)))return;
 const uint8_t *wall=field_next(adj,cy);
 if(!wall)return;
 int col=right?0:30,n=0,choices[15];
 for(int b=0;b<15;b++){
  const uint8_t *p=wall+b*64+col;
  if(p[0]!=255&&p[1]!=255&&p[32]!=255&&p[33]!=255&&!wet_block(p))choices[n++]=b;
 }
 if(!n)return;
 join->wall=wall;join->col=col;
 for(int d=0;d<16;d++){
  unsigned seed=1u+((area*1024+cy*32+cx)*16+d);
  fill_pick(&seed);
  join->depth[d]=3+fill_pick(&seed)%5;
  for(int b=0;b<15;b++)join->donor[b][d]=choices[fill_pick(&seed)%n];
 }
}
static void underpass_tile(const Underpass *join,const uint8_t *floor,int column,int row,int *t,int *pal){
 int d=column/2,b=row/2;
 if(join->lift){
  if(b>=join->depth[d]&&!wet_block(floor+896+2*d)){*t=255;*pal=0;}
  return;
 }
 if(!join->wall||b>=15||b<join->depth[d]||*t==255||wet_block(floor+896+2*d))return;
 int u=join->col+(column&1),v=2*join->donor[b][d]+(row&1);
 *t=join->wall[v*32+u];*pal=tile_palette(join->wall,u,v);
}
// Depth in 16-pixel courses. Both views sample the same world column.
static int pool_courses(int cx,int cy,int column){
 unsigned seed=1u+((area*1024+cy*32+cx)*16+column/2);
 fill_pick(&seed);
 return 2+fill_pick(&seed)%3;
}
// For pools away from a shaft, use a complete dry block from this room.
static int bed_block(const uint8_t *src,int column,int row){
 if(!src)return -1;
 for(int y=28;y>=0;y-=2)for(int i=0;i<16;i++){
  int x=(column/2+row/2*5+i)%16*2;
  const uint8_t *p=src+y*32+x;
  if(p[0]!=255&&p[1]!=255&&p[32]!=255&&p[33]!=255&&!wet_block(p))return y*32+x;
 }
 return -1;
}
static void pool_bed(const Underpass *join,const uint8_t *floor,int column,int row,int *t,int *pal){
 const uint8_t *src=floor;
 int pos;
 if(join->wall&&row<30){
  src=join->wall;pos=join->donor[row/2][column/2]*64+join->col;
 }else pos=bed_block(src,column,row);
 if(pos<0){*t=255;*pal=0;return;}
 int u=pos%32+(column&1),v=pos/32+(row&1);
 *t=src[v*32+u];*pal=tile_palette(src,u,v);
}
// Synthesise only the hidden margin. Never write to terrain, priority,
// collision, guest actor or map data. Anchor blocks to the room, not time.
void shaft_backdrop(uint32_t *out,int width,int height,int native_x0){
 if(width!=426||native_x0!=85||height>240||field_x<0||
    field_y<0||area>4||!(g_ppumask&8))return;
 int x=(field_x+128)/256,base=(g_ppuctrl&16)?4096:0;
 if(x>=32)return;
 for(int first=0;first<height;){
  int cy=(field_y+first)/240,top=cy*240-field_y,end=top+240;
  if(cy>=32)break;
  if(end>height)end=height;
  if(shaft_rows[first]==3){first=end;continue;}
  const uint8_t *room=met_render_room_terrain(x,cy);
  const uint8_t *lift=descending_lift(x,cy-1);
  for(int left=0;left<2;left++){
   if(shaft_rows[first]&(left?2:1))continue;
   const uint8_t *above=pool_above(x,cy,left);
   int cx=x+(left?-1:1);
   Underpass join={0};
   if((unsigned)cx<32&&cy>0&&!field_next(cx,cy)&&
      (above||field_zone(x,cy-1)==area)){
    underpass_init(&join,cx,cy,left);
    if(join.lift)above=met_render_room_terrain(cx,cy-1);
   }
   // Opposite the corridor, continue the closed metal wall into
   // the empty margin. Never extend it through a connected door.
   int stack=lift&&!join.lift&&!(shaft_doors(x,cy-1)&(left?2:1));
   const uint8_t *src=stack?lift:room;
   if(stack)above=NULL;
   if(join.lift?!above:!src)continue;
   int col=left?0:30,choices[15],count=0;
   for(int b=0;!stack&&!join.lift&&b<15;b++){
    const uint8_t *p=src+b*64+col;
    if(p[0]!=255&&p[1]!=255&&p[32]!=255&&p[33]!=255&&!wet_block(p))choices[count++]=b;
   }
   for(int b=0;b<15;b++){
    if(top+16*b>=end||top+16*b+16<=first)continue;
    FillCourse course;
    if(join.wall||join.lift)fill_course(&course,above,cx,cy,b);
    for(int d=0;d<6;d++){
     unsigned seed=1+((((area*32+cy)*32+x)*2+left)*16+b)*8+d;
     fill_pick(&seed);
     if(stack&&b>=lift_depth[d])continue;
     // Finish each support with a solid block from the platform.
     int donor=stack?(b+1==lift_depth[d]?8:6):b;
     if(d&&count&&!wet_block(src+b*64+col))donor=choices[fill_pick(&seed)%count];

     for(int half=0;half<2;half++){
      int start=85+shaft_shift+(left?-16*(d+1):256+16*d)+8*half;
      if(start+8<=0||start>=width)continue;
      int ax=left?30-2*d+half:2*d+half;
      int water=above?liquid_body(above[928+ax]):-1;
      int bed=water>=0&&b>=pool_courses(cx,cy,ax);
      if(bed)water=-1;
      for(int part=0;part<2;part++){
       int y0=top+b*16+part*8,ty=donor*2+part,tx=col+half;
       int t=join.lift?255:src[ty*32+tx],pal=join.lift?0:tile_palette(src,tx,ty);
       if(join.wall||join.lift){
        int u=2*course.block[ax/2]+(ax&1),v=28+part;
        int ft=above[v*32+u],fp=tile_palette(above,u,v);
        if(ft!=255){
         underpass_tile(&join,above,ax,b*2+part,&ft,&fp);
         t=ft;pal=fp;
        }
       }
       if(bed&&join.wall)pool_bed(&join,above,ax,b*2+part,&t,&pal);
       if(water>=0){t=water;pal=tile_palette(above,ax,29);}
       if(t==255)continue;
       const uint32_t *art=hd_ready?find_tile(0,pal,t,0,field_x+start-85):NULL;
       unsigned offset=art&&water>=0?pool_offset((x+(left?-1:1))*32+ax,cy*30+b*2+part):0;
       const uint8_t *bits=g_chr_ram+base+t*16;
       for(int v=0;v<8;v++){
        int y=y0+v;
        if(y<first||y>=end)continue;
        for(int u=0;u<8;u++){
         int px=start+u;
         if((unsigned)px>=426)continue;
         int ci=((bits[v]>>(7-u))&1)|(((bits[v+8]>>(7-u))&1)<<1);
         uint32_t color0=terrain_pixel(field_x+px-85,pal,ci);
         out[y*426+px]=color0;
         if(hd_ready)for(int j=0;j<2;j++)for(int i=0;i<2;i++){
          uint32_t *dest=hd_pixels+(2*y+j)*852+2*px+i;
          uint32_t c=art?blend(*dest,pool_texel(art,2*u+i,2*v+j,offset)):ci?color0:*dest;
          *dest=c;
         }
        }
       }
      }
     }
    }
   }
  }
  first=end;
 }
}
int hds_field(uint32_t *dst,int fill_tiles){
 if(!field_camera||g_ram[29]||g_ram[30]!=3||!(g_ppumask&8)||(g_ram[0x74]&15)>4)return 0;
 if(field_x<0||field_y<0||field_x>=32*256||field_y>=32*240)return 0;
 int x=field_x/256,scroll=field_x%256,cy=field_y/240+1,off=field_y%240;
 int base=(g_ppuctrl&16)?4096:0;
 // A horizontal camera may straddle two rooms. Resolve the lower cell
 // independently on each side, including when the floor above is solid.
 const uint8_t *room[2]={0},*floor[2]={0};
 Underpass border[2][2]={0};
 int fill_start[2]={0};
 FillCourse course[2];
 int count=scroll&&x<31?2:1;
 for(int i=0;i<count;i++){
  room[i]=field_next(x+i,cy);
  if(fill_tiles&&!room[i]){
   int cx=x+i;
   floor[i]=met_render_room_terrain(cx,cy-1);
   if(floor[i])for(int right=0;right<2;right++)underpass_init(&border[i][right],cx,cy,right);
  }
 }
 int actor_rows=room[0]&&!scroll&&!(g_ram[0x49]&2)?192:0;
 int surface[512];for(int i=0;i<512;i++)surface[i]=384;
 for(int j=0;j<192;j++){
  int y=j+off;
  if(y==240){
   for(int i=0;i<count;i++)if(room[i]){
    fill_start[i]=j;floor[i]=room[i];room[i]=field_next(x+i,cy+1);
   }
   if(!room[0]&&actor_rows)actor_rows=j;
  }
  if(fill_tiles)for(int i=0;i<2;i++){
   int d=j-fill_start[i];
   if(!room[i]&&!(d&15))
    fill_course(course+i,floor[i],x+i,cy+(fill_start[i]!=0),d/16);
  }
  for(int px=0;px<256;){
   int wx=scroll+px,side=wx/256,tx=(wx/8)&31;
   int fill=!room[side],depth=fill?j-fill_start[side]:0;
   const uint8_t *src=fill?floor[side]:room[side];
   int ty=fill?28+((depth/8)&1):(y%240)/8,v=fill?(depth&7):(y&7);
   unsigned offset=0;
   if(fill&&fill_tiles){
    int b=tx/2;
    tx=2*course[side].block[b]+(tx&1);
   }
   int t=src?src[ty*32+tx]:255;
   int a=src?src[960+(ty/4)*8+tx/4]:0,pal=(a>>((ty&2)*2+(tx&2)))&3;
   if(fill&&!off){
    EdgeTile e=edge_tiles[ty-28][(px+(scroll&7))/8];
    if(e.valid&&(depth<16||e.tile==255)){t=e.tile;pal=e.palette;}
   }
   if(fill&&fill_tiles){
    int column=(wx/8)&31;
    int liquid=src?liquid_body(src[928+column]):-1;
    int tint=src?tile_palette(src,column,29):0;
    if(!off){
     EdgeTile edge=edge_tiles[1][(px+(scroll&7))/8];
     if(edge.valid){liquid=liquid_body(edge.tile);tint=edge.palette;}
    }
    int right=!(border[side][0].wall||border[side][0].lift)||
              ((border[side][1].wall||border[side][1].lift)&&column>=16);
    if(src&&liquid<0)underpass_tile(&border[side][right],src,column,depth/8,&t,&pal);
    if(liquid>=0&&depth/16>=pool_courses(x+side,cy+(fill_start[side]!=0),column))
     pool_bed(&border[side][right],src,column,depth/8,&t,&pal);
    else if(liquid>=0){t=liquid;pal=tint;offset=pool_offset((field_x+px)/8,(field_y+240+j)/8);}
   }
   // An empty cell shows only the unshaded backdrop when fill is off.
   if(fill&&!fill_tiles){t=255;pal=0;}
   const uint32_t *art=hd_ready&&t!=255?find_tile(0,pal,t,0,field_x+px):NULL;
   const uint8_t *bits=g_chr_ram+base+t*16;
   for(int u=wx&7;u<8&&px<256;u++,px++){
    int ci=t==255?0:((bits[v]>>(7-u))&1)|(((bits[v+8]>>(7-u))&1)<<1);
    if(!fill&&hd_ready&&(area==1||area==3)&&liquid_body(t)>=0&&surface[2*px]==384)
     surface[2*px]=surface[2*px+1]=j*2;
    field_solid[j][px]=ci!=0;
    uint32_t c=terrain_pixel(field_x+px,pal,ci);
    for(int b=0;b<2;b++)for(int k=0;k<2;k++){
     uint32_t value=c;
     if(hd_ready&&(art||!ci)){
      int wy=sy+480+j*2+b,ax=sx+170+px*2+k;
      if(wy>=1440)wy-=720;
      if(ax>=1536)ax-=768;
      value=cave(wy*1536+ax,170+px*2+k);
      if(art)value=blend(value,pool_texel(art,2*u+k,2*v+b,offset));
     }
     dst[(2*j+b)*512+px*2+k]=0xff000000|value;
    }
   }
  }
 }
 if(hd_ready)fx_heat(dst,512,384,surface,field_x*2);
 if(actor_rows)hds_field_actors(dst,actor_rows);
 if(hd_ready)lift_fade(dst,512*384);
 return 192;
}

// Sample both halves as one image so the centre seam also rotates.
int hds_rocket(uint32_t *out,int width,int margin,int x,int y,int t,int attr,const uint8_t *opaque,const uint8_t *chr){
 int flip=!!(attr&64),right=(t==0x5f)^flip;
 int cx=x+8-right*8,cy=y+4,best=20,angle=0;
 for(int i=0;i<3;i++){
  const uint8_t*p=g_ram+976+16*i;
  if(*p!=11||!p[8])continue;
  int dx=(int8_t)p[9],dy=(int8_t)p[8];
  if(dx&&((dx>0)!=flip))continue;
  int ax=(int8_t)(p[14]-field_x-cx+margin);
  int ay=(p[13]-field_y-cy+8040)%240-120;
  int dist=abs(ax)+abs(ay);
  if(dist<best){best=dist;angle=dx?(dy<0?-1:1)*(dx<0?-1:1):2;}
 }
 if(!angle)return 0;
 if(right)return 1;
 const uint32_t*parts[2]={NULL,NULL};
 if(hd_ready)for(int k=0;k<2;k++)parts[k]=find_tile(1,attr&3,94+k,attr>>6,0);
 int scale=hd_ready?2:1;
 for(int j=-10*scale;j<10*scale;j++)for(int i=-10*scale;i<10*scale;i++){
  int px=cx*scale+i,py=cy*scale+j;
  if((unsigned)px>=width*scale||(unsigned)py>=240*scale)continue;
  int index=py/scale*width+px/scale;
  if(((attr&32)&&opaque[index])||!shaft_visible(px/scale-margin,py/scale))continue;
  int u=angle==2?(flip?j:-1-j):((181*(i+angle*j)+(angle>0?181:0))>>8);
  int v=angle==2?(flip?-1-i:i):((181*(j-angle*i)+(angle<0?181:0))>>8);
  u+=8*scale;v+=4*scale;
  if((unsigned)u>=16*scale||(unsigned)v>=8*scale)continue;
  if(flip)u=16*scale-1-u;
  if(attr&128)v=8*scale-1-v;
  int part=u/(8*scale);
  if(hd_ready&&parts[part]){
   uint32_t*d=hd_pixels+py*852+px;
   *d=blend(*d,parts[part][16*v+u%16]);
  }else{
   const uint8_t*b=chr+(94+part)*16+v/scale;
   int bit=7-(u/scale%8),c=((b[0]>>bit)&1)|((b[8]>>bit&1)<<1);
   if(c)(hd_ready?hd_pixels:out)[py*width*scale+px]=g_nes_palette[g_ppu_pal[16+4*(attr&3)+c]&63];
  }
 }
 return 1;
}
