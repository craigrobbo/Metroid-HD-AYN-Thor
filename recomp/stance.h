// Sample the player's installed suit atlas. Keep the visor and backpack
// on the torso and rotate only the forearm around its elbow.
extern int hds_crouch,hds_aim;
#if __has_include("user_hd.h")
#include "user_hd.h"
#endif
static void stance(int row,int x,int y,int flip,int suit,int behind,const uint8_t*opaque){
#if __has_include("user_hd.h")
 if(hds_aim!=2){
  int column=(hds_crouch?3:0)+(hds_aim<0?1:hds_aim?2:0);
  const uint32_t *art=user_hd+((suit&2)+!flip)*56*336+column*56;
  int centre=2*x+(flip?16:48);
  // Keep the extra rows above the visor. Sample the last section of
  // the level barrel in its local coordinates so both diagonals have
  // the same rounded rim and shadow, including the kneeling frames.
  const uint32_t *level=user_hd+(suit&2)*56*336;
  // Left-facing missile stance in the imported suit sheet, frame 0.
  const uint32_t *missile=wall+6*PANEL+(((suit&2)+1)*800+128)*640;
  int air=g_ram[768]==2||(g_ram[768]==1&&(g_ram[788]==24||g_ram[776]));
  int running=!air&&(row==1||row==3||row==11||g_ram[768]==1);
  int stride=(camera_x+x-85+(flip?-8:8))*(flip?1:-1);
  int f=air?((cyc_ring_frame%35)*2+1)/7:((stride%50+50)%50)/5;
  int vy=(int8_t)g_ram[776];
  int strip=air?(vy< -1?4:vy>0?6:5):3;
  const uint32_t *legs=wall+6*PANEL+(suit*800+strip*64)*640+f*64;
  for(int j=-12;j<63;j++)for(int i=-40;i<40;i++){
   int px=centre+i,py=2*y+1+j;
   if((unsigned)px>=852||(unsigned)py>=480||(behind&&opaque[py/2*426+px/2]))continue;
   int u=(i+40)*56/80,v=(630+j*43)/63;
   uint32_t c=art[v*336+u];
   if(hds_aim&&g_ram[0x10e]){
    // Rotate in output pixels so the two thin jaws survive scaling.
    // Align the band and opening around source pixel (26,20).
    int dx2=(flip?2*i+1:-2*i-1)-42;
    int dy2=2*j+1-(hds_aim<0?7:65)-(hds_crouch?26:0);
    int mx=(53*256-181*(dx2+hds_aim*dy2))>>9;
    int my=(41*256+181*(dy2-hds_aim*dx2))>>9;
    // Include transparent pixels to remove the closed rim between jaws.
    if(mx>=17&&mx<=29&&my>=14&&my<=26)c=missile[my*640+mx];
   }else if(hds_aim){
    int dx=(flip?u:55-u)-42,dy=v-(hds_crouch?9:0)-(hds_aim<0?12:32);
    int along=((dx+hds_aim*dy)*181+128)>>8;
    int across=((dy-hds_aim*dx)*181+128)>>8;
    if(along>=-3&&along<=4&&abs(across)<=3){
     uint32_t cap=level[(23+across)*336+43+along];
     if(cap>>24)c=cap;
    }
   }
   if(!hds_crouch&&(running||air)&&j>=31){
    int ahead=flip?i:-i;
    int col=(air?48:32)-ahead;
    uint32_t moving=(unsigned)col<64?legs[j*640+col]:0;
    // The downwards muzzle overlaps the front thigh.
    if(!(hds_aim>0&&ahead>=13&&j<44&&c>>24))c=moving;
   }
   if(c)hd_pixels[py*852+px]=blend(hd_pixels[py*852+px],c);
  }
  return;
 }
#endif
 // The airborne firing strip has the shoulder and helmet in the
 // same coordinate system as the rise, apex and descent strips.
 int down=hds_aim==2;
 int vy=(int8_t)g_ram[776];
 int phase=vy< -1?0:vy>0?2:1;
 int frame=down?((cyc_ring_frame%35)*2+1)/7:0;
 const uint32_t *atlas=wall+6*PANEL+suit*800*640+frame*64;
 const uint32_t *s=atlas+(down?7+phase:2)*64*640;
 const uint32_t *legs=atlas+(4+phase)*64*640;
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
  if(down&&j>=31)c=legs[j*640+i];
  int dx=i-42,dy=j-21-(hds_crouch?16:0);
  int a=hds_aim==2?42-dy:hds_aim?42+((181*dx-181*hds_aim*dy+128)>>8):i;
  int b=hds_aim==2?21+dx:hds_aim?21+((181*dy+181*hds_aim*dx+128)>>8):21+dy;
  if(a>=21&&a<44&&b>=13&&b<26&&s[b*640+a]>>24)c=s[b*640+a];
  if(c)hd_pixels[py*852+px]=blend(hd_pixels[py*852+px],c);
 }
}
