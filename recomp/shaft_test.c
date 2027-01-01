#define main other
#include "engine.c"
#undef main
#include "cyc_presentation.h"
static uint32_t buf[426*240],sky[852*480];
int main(){
 hd_load("assets/textures.bin");assert(boot("user.nes"));int w,h;short pcm[4096];
 for(int i=0;i<760;i++){
 step(i==90||i==180?16:0,&w,&h);cyc_audio_read(pcm,4096);}
 assert(hd_ready);fx_options=0;
 uint8_t*r=(uint8_t*)cyc_cpu_ram();r[0x49]=0;
 for(int hd=0;hd<=1;hd++){
  hd_on=hd;hd_ready=0;assert(met_render_frame(buf,426,240,85,NULL,NULL));
  int leaks=0,hud=0;
  memcpy(sky,hd_pixels,sizeof sky);
  int ox,oy,hor;assert(met_render_camera(&ox,&oy,&hor));assert(!hor);
  hd_begin(ox,oy,426);
  for(int y=0;y<240;y++)for(int x=0;x<426;x++)if(x<85||x>=341){
    int idx=2*y*852+2*x;
    int diff=hd?sky[idx]!=hd_pixels[idx]:buf[y*426+x]!=g_nes_palette[g_ppu_pal[0]&63];
    if(diff){if(y<56&&x<85)hud++;else leaks++;}
  }
  printf("shaft hd=%d leaks=%d hud=%d origin=%d,%d\n",hd,leaks,hud,ox,oy);fflush(stdout);
  assert(!leaks&&hud);
 }
 hd_begin(7*256,7*240,426);memcpy(sky,hd_pixels,sizeof sky);
 r[80]=8;r[0x4d]^=1;hd_begin(7*256,7*240,426);assert(!memcmp(sky,hd_pixels,sizeof sky));
 hd_begin(13*256,7*240,426);assert(memcmp(sky,hd_pixels,sizeof sky));
 puts("background passed");
 static uint32_t view[512*384];
 // Change the cartridge palette at several positions on either side of
 // the tunnel. Neither the backdrop nor the synthetic terrain should pop.
 uint8_t savedPal[16];memcpy(savedPal,g_ppu_pal,16);
 const uint8_t east[16]={15,32,16,0,15,40,25,23,15,39,17,7,15,40,22,23};
 for(int dx=-256;dx<=256;dx+=32){
  int ox=12*256+dx;
  hd_begin(ox,7*240,426);
  assert(hds_field(view,1)==192);
  memcpy(sky,hd_pixels,sizeof sky);
  uint32_t cols[2][4];
  for(int i=0;i<2;i++)memcpy(cols[i],terrain_colors(3200-1+i,3,NULL),sizeof cols[i]);
  assert(memcmp(cols[0],cols[1],sizeof cols[0]));
  memcpy(g_ppu_pal,east,16);
  hd_begin(ox,7*240,426);
  assert(!memcmp(sky,hd_pixels,sizeof sky));
  for(int i=0;i<2;i++)assert(!memcmp(cols[i],terrain_colors(3200-1+i,3,NULL),sizeof cols[i]));
  assert(hds_field(sky,1)==192&&!memcmp(view,sky,sizeof view));
  memcpy(g_ppu_pal,savedPal,16);
 }
 puts("Brinstar palette switch stable at 17 camera positions");
 for(int hd=0;hd<=1;hd++){
  hd_on=hd;hd_ready=0;
  hd_begin(11*256,10*240,426);
  assert(hds_field(view,1)==192);
  unsigned distinct=0;
  for(int i=1;i<512*384;i++)distinct+=view[i]!=view[i-1];
  assert(distinct>1000);
  printf("field %d colours %u\n",hd,distinct);
  hd_begin(11*256,10*240+156,426);
  assert(hds_field(view,1)==192);
  hd_begin(11*256,13*240+156,426);
  assert(hds_field(view,1)==192);
  hd_begin(11*256,14*240,426);
  assert(hds_field(view,1)==192);
  r[0x49]=2;hd_begin(11*256,10*240,426);
  assert(hds_field(view,1)==192);r[0x49]=0;
  // Scroll across a cell seam. A one-pixel camera step must shift the
  // existing floor by exactly two output pixels in both graphics modes.
  r[0x49]=2;
  hd_begin(3*256+127,14*240,426);
  assert(hds_field(view,1)==192);
  memcpy(sky,view,sizeof view);
  hd_begin(3*256+128,14*240,426);
  assert(hds_field(view,1)==192);
  // Transparent gaps show the independently scrolling HD backdrop.
  int same=0;
  for(int j=0;j<384;j++)for(int i=0;i<510;i++)
   same+=sky[j*512+2+i]==view[j*512+i];
  assert(hd?same>384*510*9/10:same==384*510);
  assert(memcmp(view,view+352*512,32*512*sizeof(uint32_t)));
  printf("corridor hd=%d scroll and variation passed\n",hd);
  // A camera spanning (5,14) and (6,14) has a lower cell only on
  // the right. Compare both halves with their aligned equivalents.
  hd_begin(5*256+128,14*240,426);
  assert(hds_field(view,1)==192);
  memcpy(sky,view,sizeof view);
  assert(hds_field(view,0)==192);
  int changed=0;
  for(int j=0;j<384;j++){
   assert(!memcmp(view+j*512+256,sky+j*512+256,256*sizeof(uint32_t)));
   for(int i=0;i<256;i++){
    changed+=view[j*512+i]!=sky[j*512+i];
    if(!hd)assert(view[j*512+i]==(g_nes_palette[g_ppu_pal[0]&63]|0xff000000));
   }
  }
  assert(changed>1000);
  assert(hds_field(view,1)==192&&!memcmp(view,sky,sizeof view));
  printf("fill toggle hd %d changed %d, room preserved, toggle restored\n",hd,changed);
  for(int side=0;side<2;side++){
   hd_begin((5+side)*256,14*240,426);
   assert(hds_field(view,1)==192);
   int matches=0;
   for(int j=0;j<384;j++)for(int i=0;i<256;i++)
    matches+=sky[j*512+side*256+i]==view[j*512+(1-side)*256+i];
   printf("mixed hd %d side %d match %d\n",hd,side,matches);fflush(stdout);
   assert(matches>(hd?384*256/2:384*256-1));
  }
  // Check a real lower room is the same through a horizontal camera
  // as it is through a shaft camera, even across a solid boundary.
  hd_begin(11*256,14*240,426);
  assert(hds_field(view,1)==192);memcpy(sky,view,sizeof view);
  r[0x49]=0;hd_begin(11*256,14*240,426);
  assert(hds_field(view,1)==192);assert(!memcmp(sky,view,sizeof view));
  r[0x49]=2;
  // Override one displayed block where no room exists below.
  hd_begin(3*256,14*240,426);assert(hds_field(view,1)==192);
  // Rearranging complete floor blocks must preserve their colour totals.
  // The native palette has no translucent pixels or moving backdrop.
  if(!hd){
   uint64_t first_sum=0;
   for(int row=0;row<12;row++){
    uint64_t sum=0;
    for(int i=0;i<32*512;i++)sum+=view[row*32*512+i]&0xffffff;
    if(!row)first_sum=sum;
    assert(sum==first_sum);
   }
   puts("floor brightness preserved across all courses");
  }
  memcpy(sky,view,sizeof view);
  hd_begin(4*256,14*240,426);
  assert(hds_field(view,1)==192);
  hd_begin(3*256,14*240,426);
  assert(hds_field(view,1)==192&&!memcmp(view,sky,sizeof view));
  uint32_t black[4]={0};
  hd_background(85,224,8,0,0,255,0,0,0,black);
  assert(hds_field(view,1)==192);
  // A shuffled block can already have the colour of the empty backdrop.
  // The seam must change. All unaffected columns must remain identical.
  assert(memcmp(sky,view,16*sizeof(uint32_t)));
  for(int j=0;j<384;j+=32){
   assert(!memcmp(sky+j*512+16,view+j*512+16,496*sizeof(uint32_t)));
  }
  r[0x49]=0;
 }
 // Rebind the test camera to Brinstar shaft cells. Only compare margins,
 // leaving the centre PPU and the status counter out of the pixel counts.
 MetWsCells *cells=(MetWsCells*)met_render_cells();
 assert(shaft_doors(10,11)&1);
 // The left wall rolls out of sight, then rolls back on the return trip.
 uint8_t oldDoor=r[0x56];
 r[0x56]=1;
 for(int dx=0;dx<=85;dx++){
  shaft_shift=-dx;
  shaft_rows[0]=shaft_mask(13,3,1);
  assert(shaft_rows[0]==(dx<85?1:3));
  assert(shaft_visible(-dx,0)&&shaft_visible(340,0));
  if(dx<85)assert(!shaft_visible(-dx-1,0));
  assert(shaft_mask(14,3,1)==3);
  // Enter a left-facing shaft from the corridor. The door moves through
  // the native viewport, whose first dx pixels still belong to the corridor.
  shaft_shift=dx;
  shaft_rows[0]=shaft_mask(11,5,1);
  assert(shaft_rows[0]==(dx<85?2:3));
  for(int x=-85;x<341;x++)assert(!!shaft_visible(x,0)==(x<256+dx));
 }
 shaft_shift=0;
 r[0x56]=0;
 assert(shaft_mask(13,3,1)==3);
 // The elevator has no walled shaft opening. Its right margin must
 // scroll with the chamber even before/after the door flag changes.
 for(int pass=0;pass<2;pass++){
  r[0x56]=pass;
  for(int step=0;step<=85;step++){
   int dx=pass?85-step:step;
   shaft_shift=dx;
   unsigned mask=shaft_mask(22,11,1);
   assert(mask==(dx<85?2:3));
   memset(shaft_rows,mask,sizeof shaft_rows);
   hd_begin(22*256-dx,11*240,426);
   memset(buf,0,sizeof buf);
   shaft_backdrop(buf,426,240,85);
   for(int x=0;x<426;x++){
    assert(!!shaft_visible(x-85,40)==(x<341+dx));
    assert(!!buf[40*426+x]==(x>=341+dx));
   }
  }
 }
 shaft_shift=0;
 r[0x56]=oldDoor;
 for(int k=0;k<3;k++){
  int cy=(int[]){11,14,7}[k],mask=(int[]){0,2,1}[k];
  for(int n=0;n<2;n++){cells->cell_x[n]=11;cells->cell_y[n]=cy+n;}
  for(int hd=0;hd<=1;hd++){
   hd_on=hd;hd_ready=0;
   assert(met_render_frame(buf,426,240,85,NULL,NULL));
   memcpy(sky,hd_pixels,sizeof sky);
   hd_begin(11*256,cy*240,426);
   int left=0,right=0;
   for(int y=56;y<240;y++)for(int x=0;x<426;x++)if(x<85||x>=341){
    int idx=2*y*852+2*x;
    int diff=hd?sky[idx]!=hd_pixels[idx]:buf[y*426+x]!=g_nes_palette[g_ppu_pal[0]&63];
    if(x<85)left+=diff;else right+=diff;
   }
   printf("cell %d hd %d mask %d left %d right %d\n",cy,hd,shaft_rows[100],left,right);fflush(stdout);
   assert(shaft_rows[100]==mask);
   assert((left>0)==!!(mask&2)&&(right>0)==!!(mask&1));
   // Compare the complete output with fill disabled and enabled. Include
   // every subpixel of the native view, HUD and both real door margins.
   static uint32_t original[426*240];
   memcpy(original,buf,sizeof original);
   shaft_fill_enabled=1;hd_ready=0;
   assert(met_render_frame(buf,426,240,85,NULL,NULL));
   int changes[2]={0,0};
   for(int y=0;y<240;y++)for(int x=0;x<426;x++){
    int i=y*426+x;
    int changed=buf[i]!=original[i];
    if(hd)for(int v=0;v<2;v++)for(int u=0;u<2;u++){
     int idx=(2*y+v)*852+2*x+u;
     changed|=sky[idx]!=hd_pixels[idx];
    }
    if(shaft_visible(x-85,y))assert(!changed);
    else changes[x<85]+=changed;
   }
   assert((changes[0]>0)==!(mask&1)&&(changes[1]>0)==!(mask&2));
   printf("sides %d hd %d left %d right %d\n",cy,hd,changes[1],changes[0]);
   shaft_fill_enabled=0;
  }
 }
 // Look down from the corridor, then across from the shaft below it.
 // The 85 overlapping pixels must show the same stepped boundary.
 for(int hd=0;hd<2;hd++){
  hd_on=hd;hd_ready=0;shaft_shift=0;
  hd_begin(14*256,3*240,426);
  assert(hds_field(view,1)==192);
  memset(shaft_rows,0,sizeof shaft_rows);
  hd_begin(13*256,4*240,426);
  shaft_backdrop(buf,426,240,85);
  int match=0;
  for(int y=0;y<192;y++)for(int x=0;x<85;x++){
   uint32_t top=hd?hd_pixels[2*y*852+2*(341+x)]:buf[y*426+341+x];
   match+=!((top^view[2*y*512+2*x])&0xffffff);
  }
  printf("vertical overlap hd %d match %d/16320\n",hd,match);fflush(stdout);
  assert(match==85*192);
 }
 // Compare the corridor floor with the same rocks passing the lift.
 for(int hd=0;hd<2;hd++){
  hd_on=hd;hd_ready=0;shaft_shift=0;
  hd_begin(21*256,11*240,426);
  assert(hds_field(view,1)==192);
  memset(shaft_rows,0,sizeof shaft_rows);
  hd_begin(22*256,12*240,426);
  memset(buf,0,sizeof buf);
  shaft_backdrop(buf,426,240,85);
  int match=0,rocks=0;
  for(int y=0;y<192;y++)for(int x=0;x<85;x++){
   // Metal supports and rock share the same mirrored silhouette.
   assert(!!buf[y*426+x]==!!buf[y*426+425-x]);
   if(!buf[y*426+x])continue;
   rocks++;
   uint32_t top=hd?hd_pixels[2*y*852+2*x]:buf[y*426+x];
   match+=!((top^view[2*y*512+2*(171+x)])&0xffffff);
  }
  printf("lift hd %d match %d rocks %d\n",hd,match,rocks);fflush(stdout);
  assert(rocks>0&&match==rocks&&rocks<85*80);
  for(int y=0;y<240;y++)for(int x=85;x<341;x++)assert(!buf[y*426+x]);
 }
 // Connected Brinstar pool. Compare all shared liquid and bed pixels.
 for(int hd=0;hd<2;hd++){
  hd_on=hd;hd_ready=0;
  hd_begin(14*256,7*240,426);
  assert(hds_field(view,1)==192);
  memset(shaft_rows,0,sizeof shaft_rows);
  hd_begin(13*256,8*240,426);
  shaft_backdrop(buf,426,240,85);
  int matches=0;
  for(int y=0;y<192;y++)for(int x=16;x<85;x++){
   uint32_t a=hd?hd_pixels[2*y*852+2*(341+x)]:buf[y*426+341+x];
   matches+=!((a^view[2*y*512+2*x])&0xffffff);
  }
  printf("liquid hd %d matches %d/13248\n",hd,matches);fflush(stdout);
  assert(matches==69*192);
 }
 // Model a left exit one room above the shaft with an acid pool in
 // the connected room. Check the pool cannot bleed through solid columns.
 cells->cell_x[0]=11;cells->cell_y[0]=10;
 cells->cell_x[1]=11;cells->cell_y[1]=11;
 const uint8_t *wet=met_render_room_terrain(10,10);assert(wet);
 memset(shaft_rows,0,sizeof shaft_rows);
 uint8_t saved[64];memcpy(saved,r+0x380,64);memset(r+0x380,0,64);
 for(int hd=0;hd<2;hd++){
  static uint32_t dry[426*240];
  hd_on=hd;hd_ready=0;r[0x390]=0;
  memset(buf,0,sizeof buf);
  hd_begin(11*256,11*240,426);shaft_backdrop(buf,426,240,85);
  memcpy(dry,buf,sizeof buf);memcpy(sky,hd_pixels,sizeof sky);
  r[0x390]=1;assert(shaft_doors(11,10)&2);
  hd_begin(11*256,11*240,426);shaft_backdrop(buf,426,240,85);
  int diff=0;
  for(int y=0;y<240;y++)for(int x=0;x<426;x++){
   int p=2*y*852+2*x;
   int changed=hd?sky[p]!=hd_pixels[p]:dry[y*426+x]!=buf[y*426+x];
   if(changed){assert(y<64&&x<85&&wet[928+(x+171)/8]==0xf1);diff++;}
  }
  printf("pool hd %d changed %d\n",hd,diff);fflush(stdout);assert(diff>0);
 }
 memcpy(r+0x380,saved,64);
}
