extern int hds_crouch,hds_aim;
// Included after the upstream Sprite type. Match adjacent helmet halves
// from the same packet before replacing any of the player's body tiles.
static int pose_x,pose_y,pose_flip,pose_row,pose_anchor,pose_palette;
static int spinning;
static int spin_tile(int t){
 return (t>=0x52&&t<=0x56)||(t>=0x62&&t<=0x66)||t==0x72||t==0x73;
}
static int pose_part(const Sprite *s){
 if(pose_anchor<0||s->hud||(s->attr&3)!=pose_palette)return 0;
 int dx=s->x-pose_x,dy=s->y-pose_y,t=s->tile;
 if(spinning)return spin_tile(t)&&dx>=-2&&dy>=0&&dx<=26&&dy<=24;
 if(pose_row==12)return (dx==0||dx==8)&&(dy==0||dy==8)&&
  (t==0x50||t==0x51||t==0x60||t==0x61);
 // The cannon is deliberately off the 8-pixel body grid. The atlas
 // already contains it. Do not absorb independent beam/projectile tiles.
 if(t==0x17)return dy==8&&dx>=2&&dx<=22;
 if(t==0x69)return dy>=-10&&dy<=-4&&dx>=8&&dx<=16;
 if(dx<0||dx>24||dy<0||dy>24||(dx&7)||(dy&7))return 0;
 return t<=3||(t>=5&&t<=10)||t==13||t==14||(t>=0x77&&t<=0x7a)||
   (t>=0x19&&t<=0x1e)||(t>=0x20&&t<=0x2e)||
   (t>=0x31&&t<=0x3c)||(t>=0x40&&t<=0x45)||(t>=0x49&&t<=0x4b);
}
static void choose_pose(const Sprite *a,int count,int tall){
 spinning=0;pose_anchor=-1;
 if((!hd_ready&&!hds_crouch&&!hds_aim)||tall)return;
 // The original game rotates the four quadrants via OAM flips. Infer
 // the box once, then draw one complete frame with a fixed floor line.
 pose_row=-1;
 // A running jump switches from the helmet packet to six rotating tiles.
 // Anchor the aimed pose on the packet centre and leave physics unchanged.
 if(hds_aim&&g_ram[768]==1){
  for(int i=0;i<count;i++){
   if(a[i].hud||(a[i].tile!=0x52&&a[i].tile!=0x54))continue;
   int left=999,right=-999,top=999,bottom=-999,n=0;
   for(int j=0;j<count;j++){
    int x=a[j].x,y=a[j].y;
    if(a[j].hud||!spin_tile(a[j].tile)||(a[j].attr&3)!=(a[i].attr&3)||
       abs(x-a[i].x)>16||abs(y-a[i].y)>16)continue;
    if(a[j].tile==0x54||a[j].tile==0x55||a[j].tile==0x56||
       (a[j].tile>=0x64&&a[j].tile<=0x66))x+=(a[j].attr&64)?2:-2;
    if(x<left)left=x;
    if(x>right)right=x;
    if(y<top)top=y;
    if(y>bottom)bottom=y;
    n++;
   }
   if(n==6&&right-left+bottom-top==24){
    pose_x=(left+right)/2-12;pose_y=(top+bottom)/2-12;
    pose_anchor=i;pose_palette=a[i].attr&3;pose_row=4;
    pose_flip=g_ram[779]&1;spinning=1;return;
   }
  }
 }
 if(g_ram[0x301]==8||g_ram[0x300]==3){
  for(int i=0;i<count;i++){
   const Sprite *b=a+i;
   if(b->hud||b->tile!=0x50)continue;
   int flags=b->attr;
   int x=b->x-((flags&64)?8:0),y=b->y-((flags&128)?8:0);
   unsigned mask=0;
   for(int j=0;j<count;j++){
    const Sprite *u=a+j;
    if(u->hud||u->attr!=flags)continue;
    int dx=u->x-x,dy=u->y-y;
    if((dx!=0&&dx!=8)||(dy!=0&&dy!=8))continue;
    int q=((dy>>2)|(dx>>3))^(flags>>6);
    if(u->tile==0x50+(q&1)+((q&2)<<3))mask|=1u<<q;
   }
   if(mask==15){
    // The cartridge shifts the box two pixels either side of centre on Y flips.
    pose_anchor=i;pose_x=x;pose_y=y;pose_row=12;pose_flip=flags&128;pose_palette=flags&3;
    return;
   }
  }
 }
 for(int i=0;i<count;i++){
  int t=a[i].tile;
  if(a[i].hud||(t!=0&&t!=2&&t!=5&&t!=9&&t!=13&&t!=0x79))continue;
  int mirror=(a[i].attr>>6)&1;
  if(t==9&&mirror)continue;
  pose_palette=a[i].attr&3;
  pose_flip=(t==13||t==0x79)?!mirror:mirror;
  pose_x=a[i].x-(mirror?16:8);pose_y=a[i].y;
  int partner=0,feet=0,jump=0,shoot=0,stand=0;
  pose_anchor=i;
  for(int j=0;j<count;j++){
   if(!pose_part(a+j))continue;
   int k=a[j].tile;
   if(k==(t==9?9:t+1)&&a[j].y==pose_y&&a[j].x==a[i].x+(mirror?-8:8))partner=1;
   if(a[j].y==pose_y+24&&k>=0x31&&k<=0x3c)feet=1;
   if(k==0x3b||k==0x3c)stand=1;
   if(k==7||k==8)jump=1;
   if(k==0x49||k==0x4a||k==0x4b)shoot=1;
  }
  if(partner&&feet){
   pose_row=t==0x79?(stand?10:11):t==9?0:t==13?2:jump?(shoot?7:4):shoot?3:1;
   return;
  }
  pose_anchor=-1;
 }
}
// Six-tile somersaults alternate between 16x24 and 24x16. The original
// horizontal packet shifts two pixels either side when mirrored.
static void spin_align(const Sprite *s,int*x,int*y){
 if(s->hud||g_ram[768]!=1)return;
 int t=s->tile;
 if((t>=0x54&&t<=0x56)||(t>=0x64&&t<=0x66))*x+=(s->attr&64)?2:-2;
 if(t==0x52||t==0x53||t==0x62||t==0x63||t==0x72||t==0x73)*y+=(s->attr&128)?-1:1;
}
#if __has_include("user_poses.h")
#include "user_poses.h"
static int custom_nes(void){return pose_row!=12&&(hds_aim||hds_crouch);}
static void nes_pose(uint32_t*out,int width,int left,const uint8_t*opaque,int attr){
 int frame=hds_aim<0?2:hds_aim?3:1;
 for(int v=0;v<32;v++)for(int u=0;u<24;u++){
  int x=left+pose_x+4+(pose_flip?u:23-u),y=pose_y+v-(hds_crouch?4:0);
  if((unsigned)x>=width||(unsigned)y>=240||((attr&32)&&opaque[y*width+x]))continue;
  int i=user_pose[v*96+frame*24+u];
  // Lower the shoulder with the crouch, then place the selected
  // forearm relative to it. A vertical shot pivots the level arm.
  if(hds_aim==2){
   i=user_pose[v*96+u];
   if(u>=12&&v>=8)i=0;
   // The cartridge builds its jump from three hip tiles and one
   // boot. Sample that packet in the facing-right reference pose.
   if(v>=16){
    int col=(u+4)/8;
    int tile=v<24?(col==0?8:col==1?7:col==2?0x22:-1):(col==2?0x32:-1);
    i=0;
    if(tile>=0){
     int addr=((g_ppuctrl&8)?4096:0)+tile*16+(v&7),bit=(u+4)&7;
     int ci=((g_chr_ram[addr]>>bit)&1)|(((g_chr_ram[addr+8]>>bit)&1)<<1);
     i=ci<2?ci:5-ci;
    }
   }
   // Pivot the barrel over the knee, retaining the tip.
   if(u>=12&&u<16&&v>=8&&v<=20){
    int arm=user_pose[(23-u)*96+v+1];
    if(arm)i=arm;
   }
  }else if(hds_crouch&&hds_aim){
   i=user_pose[v*96+24+u];
   if(u>=12&&v>=14&&v<26)i=user_pose[(v-8)*96+frame*24+u];

  }
  if(!hds_crouch&&hds_aim&&hds_aim!=2&&v>=17&&!(hds_aim>0&&u>=17&&v<22)){
   // Use the three supplied running packets' stride positions and tuck
   // the trailing boot during ascent. Mirror after sampling.
   int stride=g_ram[771],vy=(int8_t)g_ram[776];
   int air=spinning||g_ram[768]==2||g_ram[788]==24;
   int shift=air?(vy<0?3:vy>0?1:2):stride==3?2:stride==4?-2:0;
   int rear=u<11;
   int sx=u+(rear?1:-1)*shift*(v-17)/14;
   int sy=v+(rear&&air?(vy<0?5:vy>0?2:4)*(v-17)/9:0);
   i=(unsigned)sx<24&&sy<32?user_pose[sy*96+sx]:0;
  }
  if(g_ram[0x10e]&&(hds_aim==1||hds_aim==-1)&&i==3){
   int tip=(hds_aim<0?4:16)+(hds_crouch?8:0);
   if((u==20||u==21)&&v==tip){out[y*width+x]=0xff07142a;continue;}
  }
  if(i)out[y*width+x]=g_nes_palette[g_ppu_pal[16+4*pose_palette+(i==1?1:5-i)]&63];
 }
}
#else
static int custom_nes(void){return 0;}
#define nes_pose(...) ((void)0)
#endif
