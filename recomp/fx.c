// Presentation only. World particles use the same camera as the widescreen tiles.
#include "fx.h"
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
int fx_options=7;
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
// Squared falloff with a brighter response on solid, textured surfaces.
static void glow(int x,int y,int r,int c,int energy){
 int rr=r*r;
 for(int j=clamp(y-r,H);j<clamp(y+r+1,H);j++){
  int dy=j-y,q=rr-dy*dy;
  for(int i=clamp(x-r,W);i<clamp(x+r+1,W);i++){
   int dx=i-x,v=q-dx*dx;if(v<=0)continue;
   int a=v*256/rr;
   unsigned col=hd_pixels[j*W+i];
   int response=144+clamp(((col>>8)&255)+(col&255),192);
   add(i,j,c,((a*a>>8)*energy*response)>>16);
  }
 }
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
void fx_begin(int ox,int oy,int area){
 int x=2*(ox-85),y=2*oy;
 if(area!=zone||abs(x-camx)>96||abs(y-camy)>96)fx_reset();
 zone=area;camx=x;camy=y;nlamp=0;clockfx=(clockfx+1)%201600;
 if(!(fx_options&SPARKS))return;
 // Two slow parallax layers of motes behind the foreground.
 for(int i=0;i<78;i++){
  int t=clockfx+i*151,hot=area==1||area==4,k=i%3+1;
  int u=wrap(97*i+i*i*13-camx*k/4+t/11,896)-22;
  int v=wrap(173*i+i*i*7-camy*k/4-t/(hot?3:8),512)-16;
  int a=56+abs((t%180)-90),c=hot?0xff6620:0x62ccff;
  add(u,v,c,a);add(u,v+1,c,a/2);
  if(i%3==0){add(u+1,v,c,a);add(u+1,v+1,c,a/2);glow(u,v,9,c,a/2);}
 }
}
void fx_player(int x,int y){lamp(x,y,102,0x134765);}
void fx_sprite(int x,int y,int t,int attr){
 x=2*x+8;y=2*y+8;
 if(t==0x7d)lamp(x+8,y+8,70+abs(clockfx%48-24)/2,0x218aff);
 if(t==0x30)lamp(x,y,53,0xffa032);
 if(t==0x4c)lamp(x,y,54,0x62aaff);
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
   int x=2*wrap(s[14]-camx/2-85,256)+170;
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
 if(fx_options&LIGHT)glow(x,y,146-t*3,0xff8334,(21-t)*13);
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
 for(int i=0;i<nlamp;i++)glow(lamps[i].x,lamps[i].y,lamps[i].r,lamps[i].c,170);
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
