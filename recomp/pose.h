// Included after the upstream Sprite type. Match adjacent helmet halves
// from the same packet before replacing any of the player's body tiles.
static int pose_x,pose_y,pose_flip,pose_row,pose_anchor,pose_palette;
static int pose_part(const Sprite *s){
 if(pose_anchor<0||s->hud||(s->attr&3)!=pose_palette)return 0;
 int dx=s->x-pose_x,dy=s->y-pose_y,t=s->tile;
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
 pose_anchor=-1;
 if(!hd_ready||tall)return;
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
