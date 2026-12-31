// Sample the player's installed suit atlas. Keep the visor and backpack
// on the torso and rotate only the forearm around its elbow.
extern int hds_crouch,hds_aim;
#if __has_include("user_hd.h")
#include "user_hd.h"
#endif
static void stance(int x,int y,int flip,int suit,int behind,const uint8_t*opaque){
#if __has_include("user_hd.h")
 if(hds_aim!=2){
  int column=(hds_crouch?3:0)+(hds_aim<0?1:hds_aim?2:0);
  const uint32_t *art=user_hd+((suit&2)+!flip)*56*336+column*56;
  int centre=2*x+(flip?16:48);
  // Keep the extra rows above the visor. Sample the last section of
  // the level barrel in its local coordinates so both diagonals have
  // the same rounded rim and shadow, including the kneeling frames.
  const uint32_t *level=user_hd+(suit&2)*56*336;
  for(int j=-12;j<63;j++)for(int i=-40;i<40;i++){
   int px=centre+i,py=2*y+1+j;
   if((unsigned)px>=852||(unsigned)py>=480||(behind&&opaque[py/2*426+px/2]))continue;
   int u=(i+40)*56/80,v=(630+j*43)/63;
   uint32_t c=art[v*336+u];
   if(hds_aim){
    int dx=(flip?u:55-u)-42,dy=v-(hds_crouch?9:0)-(hds_aim<0?12:32);
    int along=((dx+hds_aim*dy)*181+128)>>8;
    int across=((dy-hds_aim*dx)*181+128)>>8;
    if(along>=-3&&along<=4&&abs(across)<=3){
     uint32_t cap=level[(23+across)*336+43+along];
     if(cap>>24)c=cap;
    }
   }
   if(c)hd_pixels[py*852+px]=blend(hd_pixels[py*852+px],c);
  }
  return;
 }
#endif
 const uint32_t *s=wall+6*PANEL+(suit*800+128)*640;
 for(int j=0;j<64;j++)for(int i=0;i<64;i++){
  int px=x*2+(flip?63-i:i),py=y*2+j;
  if((unsigned)px>=852||(unsigned)py>=480||(behind&&opaque[py/2*426+px/2]))continue;
  int v=j-(hds_crouch?16:0),u=i;
  if(hds_crouch&&v>=32){
   // Front boot under knee, back shin folded along the floor.
   if(i<43){
    if(j<54){u=i+6;v=32+(j-48)*2;}
    else {u=i+4;v=44+(j-54)*2;}
    if(u>=46)continue;
   }
   else if(j>=54){u=46+j-54;v=i;}
   else {u=i;v=32+(v-32)*2;}
  }
  uint32_t c=0;
  if((unsigned)v<64&&(unsigned)u<64&&!(u<42&&v>=13&&v<=25))c=s[v*640+u];
  int dx=i-42,dy=j-21-(hds_crouch?16:0);
  int a=hds_aim==2?42-dy:hds_aim?42+((181*dx-181*hds_aim*dy+128)>>8):i;
  int b=hds_aim==2?21+dx:hds_aim?21+((181*dy+181*hds_aim*dx+128)>>8):21+dy;
  if(a>=21&&a<44&&b>=13&&b<26&&s[b*640+a]>>24)c=s[b*640+a];
  if(c)hd_pixels[py*852+px]=blend(hd_pixels[py*852+px],c);
 }
}
