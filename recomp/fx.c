#include "cyc_core.h"
// Presentation only. World particles use the same camera as the widescreen tiles.
#include "fx.h"
#include "shot_x.h"
#include "hd.h"
#include "cyc_presentation.h"
#include "cyc_ring.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
enum { W=852,H=480,MAX_P=160 };
typedef struct {float x,y,vx,vy; int life,max;} Spark;
typedef struct {int x,y,age;} Blast;
typedef struct {int x,y,r,c;} Lamp;
static Spark p[MAX_P];
static Blast blasts[6];
static Lamp lamps[24];
static int camx,camy,zone=-1,clockfx,nlamp,head,boom,kick,previous[3],lastx[3],lasty[3];
static unsigned seed;
int fx_options=15,beam_strength=3;
#ifndef __ANDROID__
int fx_hits,fx_kicks;
#endif
static unsigned roll(void){seed=seed*1664525u+1013904223u;return seed>>16;}
static int clamp(int x,int hi){return x<0?0:x>hi?hi:x;}
static int wrap(int x,int n){return (x%n+n)%n;}
static inline void add(int x,int y,int rgb,int a){
 if((unsigned)x>=W||(unsigned)y>=H||a<=0)return;
 uint32_t *d=hd_pixels+y*W+x,c=*d;
 int r=((c>>16)&255)+((rgb>>16)*a>>8);
 int g=((c>>8)&255)+(((rgb>>8)&255)*a>>8);
 int b=(c&255)+((rgb&255)*a>>8);
 *d=0xff000000u|(clamp(r,255)<<16)|(clamp(g,255)<<8)|clamp(b,255);
}
// Soft screen blend. Dark cavities reflect little light and each colour
// channel only uses its remaining headroom, preserving the HD highlights.
static inline void bounce(int x,int y,int c,int energy){
 if(energy<=0)return;
 uint32_t *dst=hd_pixels+y*W+x,pixel=*dst;
 int r=(pixel>>16)&255,g=(pixel>>8)&255,b=pixel&255;
 int luma=(r+2*g+b)>>2;
 int a=(clamp(energy,220)*(24+clamp(luma*2,200)))>>8;
 r+=((255-r)*(c>>16)*a+32768)>>16;
 g+=((255-g)*((c>>8)&255)*a+32768)>>16;
 b+=((255-b)*(c&255)*a+32768)>>16;
 *dst=0xff000000u|(r<<16)|(g<<8)|b;
}
// A vertical segment with round ends. Point lights use a zero length.
static void spill(int x,int y,int length,int r,int c,int energy){
 int rr=r*r;
 for(int j=clamp(y-r,H);j<clamp(y+length+r+1,H);j++){
  int dy=j-y-clamp(j-y,length),q=rr-dy*dy;
  for(int i=clamp(x-r,W);i<clamp(x+r+1,W);i++){
   int dx=i-x,v=q-dx*dx;if(v<=0)continue;
   int a=v*256/rr;
   bounce(i,j,c,(a*a*energy)>>16);
  }
 }
}
static void glow(int x,int y,int r,int c,int energy){
 spill(x,y,0,r,c,energy);
}
static void lamp(int x,int y,int r,int c){
 if((fx_options&LIGHT)&&nlamp<24&&x>=-r&&x<W+r&&y>=-r&&y<H+r)
  lamps[nlamp++]=(Lamp){x,y,r,c};
}
static void spark(int x,int y,float vx,float vy,int life){
 p[head]=(Spark){x+camx,y+camy,vx,vy,life,life};head=(head+1)%MAX_P;
}
void fx_reset(void){
 memset(p,0,sizeof p);memset(blasts,0,sizeof blasts);memset(previous,0,sizeof previous);
 kick=head=boom=nlamp=clockfx=0;zone=-1;seed=8917;
}
// Sources are recorded from the visible tile stream in HD coordinates.
// Render the room pass before the actor packet, leaving sprites and HUD clear.
typedef struct {int x,y,type;} Fixture;
static Fixture fixtures[80];
static int count,fluid[W];
static const int hues[]={0x1d93ff,0xff5422,0x35dda1,0x9871ff,0xff335e};
static const int pools[]={0xff9928,0xff4b0c,0x60ff57,0xff6045,0xff3050};
static void room_start(void){
 count=0;
 for(int i=0;i<W;i++)fluid[i]=H;
}
void fx_tile(int x,int y,int t){
 if(t==0xf0||t==0xf1||(zone==1&&(t==0xba||t==0xbb))){
  for(int i=clamp(x,W);i<clamp(x+16,W);i++)if(y<fluid[i])fluid[i]=y;
  return;
 }
 if(!(fx_options&ROOM)||count>=80)return;
 int type=0;
 if(zone==0&&t==0x0e)type=1;
 else if(zone==0&&t==0x60)type=2;
 else if(zone==1&&t==0x1b)type=5;
 else if(zone==1&&t==0x23&&wrap(x+camx,96)<32)type=6;
 else if((zone==1&&t==0x00)||(zone==3&&t==0x34)||
         (zone==2&&t==0x06)||(zone==4&&t==0x88))type=3;
 else if(t==0x88||t==0x8a)type=4;
 if(type)fixtures[count++]=(Fixture){x,y,type};
}
static int pulse(int phase,int span){
 return abs(wrap(clockfx+phase,span*2)-span);
}
// Refract the background only, before actors or HUD. Source columns
// are real visible pools, never the decorative fill below the viewport.
extern int hds_weather;
// Sample untouched scanlines. Only actual liquid surfaces seed heat,
// including those in visible adjacent rooms and below the main camera.
void fx_heat(uint32_t *pixels,int width,int height,const int *pools,int origin){
 if(!hds_weather||(zone!=1&&zone!=3)||width>W||height>H)return;
 int last=0;
 for(int x=0;x<width;x++)if(pools[x]>0&&pools[x]<height&&pools[x]>last)last=pools[x];
 if(!last)return;
 float t=(cyc_ring_frame%3600)*.00174532925f;
 int wave[H+64],phase[W],gain[W],surface[W];
 for(int d=0;d<H+64;d++){
  float a=1.f-.75f*d/(H+64);
  wave[d]=a*1.08f*(304*sinf(.071f*d+27*t)+154*sinf(.131f*d+41*t));
 }
 for(int x=0;x<width;x++){
  int dist=0;
  surface[x]=pools[x];
  while(surface[x]>=height&&++dist<48){
   if(x>=dist&&pools[x-dist]<height)surface[x]=pools[x-dist];
   else if(x+dist<width)surface[x]=pools[x+dist];
  }
  gain[x]=(48-dist)*256/48;
  phase[x]=20+(int)(10*sinf((x+origin)*.039f+9*t)+7*sinf((x+origin)*.081f-13*t));
 }
 uint32_t row[W];
 for(int y=0;y<last;y++){
  uint32_t *out=pixels+width*y;
  memcpy(row,out,width*sizeof(*row));
  for(int x=2;x<width-2;x++){
   int d=surface[x]-y;
   if(!gain[x]||d<=0)continue;
   int w=wave[d+phase[x]]*gain[x]/256;
   int step=w<0?-1:1;
   w=abs(w);
   int col=x+step*(w>>8);w&=255;
   uint32_t a=row[col],b=row[col+step];
   out[x]=0xff000000u|((((a&0xff00ff)*(256-w)+(b&0xff00ff)*w)>>8)&0xff00ff)|
                       ((((a&0xff00)*(256-w)+(b&0xff00)*w)>>8)&0xff00);
  }
 }
}
void fx_room(void){
 fx_heat(hd_pixels,W,H,fluid,camx);
 if(!(fx_options&ROOM))return;
 int tint=hues[zone];
 for(int n=0;n<count;n++){
  int x=fixtures[n].x,y=fixtures[n].y,k=fixtures[n].type;
  int a=pulse((x+camx)/3+y+camy,64)/6;
  if(k==1){
   for(int u=8;u<=24;u+=16){
    glow(x+u,y+8,12,0xff683a,34+a);
    add(x+u,y+8,0xff9044,52+a);
   }
  }else if(k==2){
   glow(x+16,y+16,44,0x50b8ff,24+a);
   glow(x+16,y+16,12,0x78cfff,29+a);
  }else if(k==5){
   glow(x+16,y+21,64,0xff7135,28+a);
   for(int u=9;u<=23;u+=14)glow(x+u,y+17,11,0xff9847,36+a);
  }else{
   int c=k==6?0xff6489:k==4?0xff7540:tint;
   glow(x+16,y+16,48,c,21+a);
   glow(x+16,y+16,14,c,26+a);
  }
 }
 // A continuous band follows the upper edge of each visible liquid span.
 for(int x=0;x<W;){
  if(fluid[x]==H){x++;continue;}
  int start=x,y=fluid[x],c=pools[zone];
  while(x<W&&fluid[x]==y)x++;
  int end=x;
  for(int i=clamp(start-80,W);i<clamp(end+80,W);i++){
   int dx=i<start?start-i:i>=end?i-end+1:0;
   int wave=pulse((i+camx)/3,36)/3;
   for(int j=clamp(y-80,H);j<clamp(y+32,H);j++){
    int dy=j>y?(j-y)*2:y-j;
    int d=6400-dy*dy-dx*dx;
    if(d<=0)continue;
    int a=d/25;
    bounce(i,j,c,(a*a*(54+wave))>>16);
    if(dy+dx<9)bounce(i,j,0xffae54,(9-dy-dx)*4);
   }
  }
  if(fx_options&SPARKS)for(int i=start;i<end;i++){
   int u=i+camx;
   if(wrap(u,37))continue;
   int t=wrap(clockfx+u*13,92),v=y-t;
   int px=i+pulse(u,14)-7;
   add(px,v,0xffdf77,144-t*2);add(px,v+1,c,118-t*2);
   glow(px,v,8,c,90-t);
  }
 }
}

void fx_begin(int ox,int oy,int area){
 int x=2*(ox-85),y=2*oy;
 if(area!=zone||abs(x-camx)>96||abs(y-camy)>96)fx_reset();
 room_start();zone=area;camx=x;camy=y;nlamp=0;clockfx=(clockfx+1)%201600;
 if(!(fx_options&SPARKS))return;
 // Two slow parallax layers of motes behind the foreground.
 for(int i=0;i<78;i++){
  int t=clockfx+i*151,hot=area==1||area==4,k=i%3+1;
  int u=wrap(97*i+i*i*13-camx*k/4+t/11,896)-22;
  int v=wrap(173*i+i*i*7-camy*k/4-t/(hot?3:8),512)-16;
  int a=26+abs((t%180)-90)/2,c=hot?0xff6620:0x62ccff;
  add(u,v,c,a);add(u,v+1,c,a/2);
  if(i%3==0){add(u+1,v,c,a);add(u+1,v+1,c,a/2);glow(u,v,9,c,a/2);}
 }
}
void fx_player(int x,int y){lamp(x,y,82,0x224566);}
// Short luminous core with a broader reflection on textured surfaces.
// Use the projectile's displayed position, including widescreen margins.
static void beam(int x,int y,int rgb){
 if(!(fx_options&LIGHT))return;
 glow(x,y,92,rgb,148*beam_strength/3);
 for(int j=-30;j<=30;j++)for(int i=-30;i<=30;i++){
  int d=900-i*i-j*j;
  if(d>0)add(x+i,y+j,rgb,(d*d*43*beam_strength)/2430000);
 }
}
void fx_sprite(int x,int y,int t,int attr){
 x=2*x+8;y=2*y+8;
 if((fx_options&ROOM)&&(t==0x0f||t==0x6a)&&!(attr&128)){
  int blue=(attr&3)==1;
  int c=blue?0x16a5ff:((attr&3)==2?0xffae24:0xff2637);
  spill(x,y,80,64,c,46+pulse(0,48)/4);
 }
 if(t==0x7d)lamp(x+8,y+8,70+abs(clockfx%48-24)/2,0x218aff);
 if(t==0x30||t==0x4c){size_t len=0;const uint8_t*r=cyc_cart_ram(&len);int gear=r&&len>0x878?r[0x878]:0;beam(x,y,gear&64?0xb243ff:gear&128?0x318aff:0xffa749);}
}
static void impact(int x,int y){
#ifndef __ANDROID__
 fx_hits++;
#endif
 if(fx_options&SHAKE)kick=9;
 blasts[boom]=(Blast){x+camx,y+camy,1};boom=(boom+1)%6;
 if(fx_options&SPARKS)for(int n=0;n<36;n++){
  float a=roll()*.000095874f,speed=1.2f+(roll()%52)*.1f;
  spark(x,y,cosf(a)*speed,sinf(a)*speed-1,12+roll()%21);
 }
}
static void weapons(void){
 for(int i=0;i<3;i++){
  const uint8_t *s=g_ram+0x3d0+16*i;
  int state=s[0];
  // Missiles enter status 4 on impact. A shot that leaves the viewport
  // goes to zero and must never create a blast at the screen edge.
  if(state==11||((state==4)&&previous[i]==11)){
   int dx0=wrap(s[14]-camx/2-85,256);
   if(g_ram[0x49]&2)dx0=shot_x(g_ram[0xfd],g_ram[0xff],s[12],s[14])+(int8_t)(g_ram[0xfd]-camx/2-85);
   int x=2*dx0+170;
   int y=2*wrap(s[13]-camy/2,240);
   int dx=x+camx-lastx[i],dy=y+camy-lasty[i];
   int tracked=previous[i]==11&&abs(dx)<=24&&abs(dy)<=24;
   if(state==4){
    if(tracked)impact(x,y);
    else impact(lastx[i]-camx,lasty[i]-camy);
   }else{
    if(!tracked)lamp(x,y,70,0xffca65);
    else{
     int u=x-3*dx,v=y-3*dy;
     lamp(u,v,70,0xff7620);
     if(fx_options&SPARKS)for(int j=0;j<3;j++){
      float vx=((int)(roll()%17)-8)*.12f-dx*.22f;
      float vy=((int)(roll()%17)-8)*.12f-dy*.22f;
      float offset=(roll()%100)*.01f;
      spark(u-dx*offset,v-dy*offset,vx,vy,5+roll()%7);
     }
    }
    lastx[i]=x+camx;lasty[i]=y+camy;
   }
  }
  previous[i]=state;
 }
}
static void draw_blast(Blast *b){
 int x=b->x-camx,y=b->y-camy,t=b->age-1;
 if(fx_options&LIGHT)glow(x,y,146-t*3,0xff8334,(21-t)*8);
 if((fx_options&SPARKS)&&t<15){
  // Pixel-stepped shock front and expanding lobes of hot gas.
  int r=10+t*4;
  for(int j=-r;j<=r;j+=2)for(int i=-r;i<=r;i+=2){
   int d=i*i+j*j;
   if(d>r*r)continue;
   int a=0,c=0xff872b;
   if(d>(r-3)*(r-3))a=(15-t)*9;
   int u=i+((j*7+t*3)&7)-3,v=j+((i*5+t)&7)-3;
   int core=12+t*2;
   if(u*u+v*v<core*core){
    c=d<core*core/3?0xffeeaa:0xff6315;a=(15-t)*19;
   }
   if(a)for(int yy=0;yy<2;yy++)for(int xx=0;xx<2;xx++)add(x+i+xx,y+j+yy,c,a);
  }
 }
 if(++b->age>21)b->age=0;
}
static void shake(void){
 static const int8_t offsets[9][2]={{1,0},{-1,0},{0,1},{1,-1},{-2,1},{2,0},{-3,-1},{3,2},{-4,-2}};
 if(!(fx_options&SHAKE))kick=0;
 if(!kick)return;
#ifndef __ANDROID__
 fx_kicks++;
#endif
 int dx=offsets[kick-1][0],dy=offsets[kick-1][1];kick--;
 for(int i=0;i<H;i++){
  int y=dy>0?H-i-1:i;
  uint32_t *out=hd_pixels+y*W,*src=hd_pixels+clamp(y-dy,H-1)*W;
  memmove(out+(dx>0?dx:0),src+(dx<0?-dx:0),(W-abs(dx))*sizeof *out);
  for(int j=0;j<abs(dx);j++)if(dx>0)out[j]=out[dx];else out[W-1-j]=out[W-1+dx];
 }
}
void fx_finish(void){
 weapons();
 for(int i=0;i<nlamp;i++)glow(lamps[i].x,lamps[i].y,lamps[i].r,lamps[i].c,102);
 for(int i=0;i<6;i++)if(blasts[i].age)draw_blast(blasts+i);
 for(int i=0;i<MAX_P;i++)if(p[i].life){
  Spark *s=p+i;
  int x=(int)s->x-camx,y=(int)s->y-camy,a=255*s->life/s->max;
  if(fx_options&SPARKS){
   int c=a>155?0xffdf78:0xff5515;
   for(int k=0;k<4;k++)add(x-(int)(s->vx*k*.35f),y-(int)(s->vy*k*.35f),c,a*(4-k)/4);
   add(x+1,y,c,a);add(x,y+1,c,a);
   if(fx_options&LIGHT)glow(x,y,8,c,a/3);
  }
  s->x+=s->vx;s->y+=s->vy;s->vx*=.96f;s->vy=s->vy*.96f+.14f;s->life--;
 }
 shake();
}
