#include "shot_x.h"
// An object carries one nametable bit. Unwrap that 512-pixel coordinate
// around the camera centre, even when the opposite slot is not resident.
static int shot_column(int origin,int nt,int x){
 int cur=g_ram[MET_PPUCTRL_ZP]&1;
 int rel=shot_x(origin&255,cur,nt,x);
 return (origin+rel+256)/256-1;
}
static int wide_shot(void){
 int i=g_ram[MET_PageIndex];
 if(i<0xd0||(i&15)||!g_ram[MET_UpdatingWeaponProjectile])return 0;
 int state=g_ram[MET_Samus+i];
 return state==11||state==4||((g_sram[MET_SamusGear-0x6000]&4)&&(state==1||state==2||state==3));
}
// Redirect only the weapon tile sample. Don't replace the live room or
// write into the other nametable, which may still belong to another room.
uint8_t hds_shot_tile(uint16_t addr,uint8_t live){
 int ox,oy,h;
 if(!s_enabled||!s_gate_wide||!wide_shot()||addr<0x6000||addr>=0x6800||
    !met_render_camera(&ox,&oy,&h)||!h)return live;
 int nt=(addr>>10)&1,offset=addr&1023,cx=shot_column(ox,nt,(offset&31)*8);
 if(offset>=960)return live;
 int resident;
 if(met_render_nt_world_x(nt,&resident)&&resident==cx*256)return live;
 const uint8_t *room=met_render_room_terrain(cx,oy/240);
 return room?room[offset]:0;
}
