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
# Keep simulation, sprite visibility and pipe population at full width.
# Only restrict new proximity-based attacks outside the native viewport.
edit(a,'    s_proximity=1;\n','''    if(hds_easy){
        int cx=s_virtual?(nt?s_other_x:s_vcx):met_render_cells()->cell_x[nt];
        int wx=cx*256+g_ram[MET_Ens_0+off+1];
        if((unsigned)(wx-s_camera_x)>=256)distance=255;
    }
    s_proximity=1;
''')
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
