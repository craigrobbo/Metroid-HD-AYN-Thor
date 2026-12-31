from pathlib import Path
def edit(path,old,new):
 p=Path(path)
 s=p.read_text()
 assert s.count(old) in (1,2),old
 p.write_text(s.replace(old,new))
a='metroid_ws_actors.c'
# The bank swap waits for NMI. Execute that frame in the main CPU loop.
edit(a,'if(s_smooth && !cyc_mod_isolated())','if(s_smooth && g_ram[MET_Elevator_status]!=6 && !cyc_mod_isolated())')
edit(a,'#include "pose.h"','#include "pose.h"\nextern int hds_easy;')
edit(a,'if(!a->used) continue;\n            int children=0;for(int j=0;j<128;j+=16) children|=a->child_extra[j];\n            if(!children && (a->native_slot>=0 || !a->extra[0])) continue;\n            const uint8_t *terrain=met_render_room_terrain(a->cx,a->cy);if(!terrain) continue;', '''if(!a->used) continue;
            int children=0;for(int j=0;j<128;j+=16) children|=a->child_extra[j];
            if(!children && (a->native_slot>=0 || !a->extra[0])) continue;
            if(hds_easy&&!children&&a->native_slot<0&&
               (unsigned)(a->cx*256+a->base[1]-s_camera_x)>=256)continue;
            const uint8_t *terrain=met_render_room_terrain(a->cx,a->cy);if(!terrain) continue;''')
edit(a,'static int s_enemy_batch;', 'static int s_enemy_batch;\nint hds_enemy_batch(void){return s_enemy_batch;}')
edit('metroid_ws.c','visible = vanilla_visible || widened_visible;', '''extern int hds_easy,hds_enemy_batch(void);
    visible = vanilla_visible || (widened_visible &&
        !(hds_easy && !projectile && hds_enemy_batch()));''')
edit(a,'if(s_residents)prepare_actors();\n    /* A new area','if(s_residents)prepare_actors();\n    int axis;met_render_camera(&s_camera_x,&s_camera_y,&axis);\n    /* A new area')
edit(a,'int base=tall?((s->tile', '''spin_align(s,&x,&sy);
        int base=tall?((s->tile''')
edit(a,'spin_align(s,&x,&sy);','int sy=s->y;spin_align(s,&x,&sy);')
edit(a,'int y=s->y+row;if(y<0','int y=sy+row;if(y<0')
edit(a,'if(!pose_part(s))hd_sprite', '''if(!hd_ready&&pose_part(s)&&custom_nes()){
                if(n==pose_anchor&&row==0)nes_pose(out,width,native_x0,opaque,s->attr);
                continue;
            }
            if(!pose_part(s))hd_sprite''')
# Skip only this poll. Pipe state and active children remain intact.
p=Path('generated/game_cyc_b1F.c')
s=p.read_text()
mark='v = cpu_ram_read_value(0xFB01, ea, v);'
assert s.count(mark)==4
p.write_text('#include <stdint.h>\nextern uint8_t pipe_poll(uint16_t,uint8_t);\n'+s.replace(mark,mark+' v=pipe_poll(ea,v);'))
