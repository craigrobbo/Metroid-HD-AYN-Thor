from pathlib import Path
p=Path('metroid_ws.c')
s=p.read_text()
mark='int metroid_ws_hook_is_object_visible(uint16_t addr) {'
assert s.count(mark)==1
s=s.replace(mark,'#include "shot.h"\n'+mark)
old='    if (!met_render_nt_world_x(0, &nt_x0) || !met_render_nt_world_x(1, &nt_x1)) return 0;'
assert s.count(old)==1
s=s.replace(old,'''    int projectile=wide_shot();
    if (!projectile && (!met_render_nt_world_x(0, &nt_x0) || !met_render_nt_world_x(1, &nt_x1))) return 0;''')
old='    wx = (((hi_nt & 1u) ? nt_x1 : nt_x0) + (int)pos_x) - origin_x;'
assert s.count(old)==1
s=s.replace(old,'''    if (projectile) wx=shot_column(origin_x,hi_nt,pos_x)*256+pos_x-origin_x;
    else wx=((hi_nt&1u)?nt_x1:nt_x0)+pos_x-origin_x;''')
p.write_text(s)
p=Path('generated/game_cyc_b1D.c')
s=p.read_text()
old='v = cpu_ram_read_value(0xD60E, ea, v);'
assert s.count(old)==4
p.write_text('#include <stdint.h>\nextern uint8_t hds_shot_tile(uint16_t,uint8_t);\n'+s.replace(old,old+' v = hds_shot_tile(ea,v);'))
p=Path('metroid_ws_actors.c')
s=p.read_text()
a=s.index('        if(cells->cell_x[nt]<0 || cells->cell_y[nt]<0) {if(!obj)break;continue;}')
b=s.index('        int rx=',a)
p.write_text('#include "shot_x.h"\n'+s[:a]+'''        int dx,dy;
        if(obj>=0xd0 && (live->ram[MET_ScrollDir]&2) &&
           (st==11 || (live->sram[MET_SamusGear-0x6000]&4))) {
            int cur=live->ram[MET_PPUCTRL_ZP]&1,scroll=live->ram[MET_ScrollX];
            if(cells->cell_x[cur]<0 || cells->cell_y[cur]<0)continue;
            dx=cells->cell_x[cur]*256+scroll+shot_x(scroll,cur,nt,live->ram[p+14])-wx;
            dy=cells->cell_y[cur]*240+live->ram[p+13]-wy;
        } else {
            if(cells->cell_x[nt]<0 || cells->cell_y[nt]<0) {if(!obj)break;continue;}
            dx=cells->cell_x[nt]*256+live->ram[p+14]-wx;
            dy=cells->cell_y[nt]*240+live->ram[p+13]-wy;
        }
'''+s[b:])
