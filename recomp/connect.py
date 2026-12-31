from pathlib import Path
def insert(file,after,extra):
 p=Path(file)
 s=p.read_text()
 assert s.count(after)==1
 p.write_text('#include "hd.h"\n'+s.replace(after,after+'\n'+extra))
insert('metroid_ws_render.c','    s_native_x0 = native_x0;', '    hd_begin(origin_x,origin_y,out_w);')
insert('metroid_ws_render.c','                int px0 = rx & 7;', '                hd_background(ox,oy,span,px0,fine_y,tile,pb,lo,hi,colors);')
insert('metroid_ws_actors.c','int chr=base+tile*16+(r&7);uint8_t lo=g_chr_ram[chr],hi=g_chr_ram[chr+8];','            hd_sprite(x,y,r&7,tile,s->attr,s->hud,s->x,opaque,lo,hi);')
insert('metroid_ws_actors.c','typedef struct { int16_t x, y; uint8_t tile, attr, hud; } Sprite;', '#include "pose.h"')
insert('metroid_ws_actors.c','int tall=(g_ppuctrl&0x20)!=0,height=tall?16:8;', '    choose_pose(present,present_count,tall);')
p=Path('metroid_ws_actors.c')
s=p.read_text()
assert s.count('hd_sprite(x,y,')==1
p.write_text(s.replace('hd_sprite(x,y,','''if(n==pose_anchor&&row==0)
                hd_pose(pose_x+native_x0,pose_y,pose_flip,pose_row,pose_palette,s->attr&32,opaque);
            if(!pose_part(s))hd_sprite(x,y,'''))
p=Path("metroid_ws_render.c")
s=p.read_text()
assert s.count("    if (!met_actors_draw(")==1
p.write_text("#include \"fx.h\"\n"+s.replace("    if (!met_actors_draw(","    if(hd_ready)fx_room();\n    if (!met_actors_draw("))

p=Path("metroid_ws_render.c")
s=p.read_text()
old="""        origin_x=s_cells.cell_x[current]*256+(sx&255);
        origin_y=s_cells.cell_y[current]*240+(sy%240);"""
new="""        int px=s_cells.cell_x[current]*256+(sx&255);
        int py=s_cells.cell_y[current]*240+(sy%240);
        origin_x=horiz?hds_scroll(origin_x,px,512):px;
        origin_y=horiz?py:hds_scroll(origin_y,py,480);"""
assert s.count(old)==1
p.write_text('#include "scroll.h"\n'+s.replace(old,new))

# Scope each side to the visible shaft cell. Recompute after the displayed
# scroll correction so that rows from different cells cannot share exits.
p=Path("metroid_ws_render.c")
s=p.read_text()
mark="    hd_begin(origin_x,origin_y,out_w);"
assert s.count(mark)==1
s=s.replace(mark,"""    int column=floordiv(origin_x+128,256);
    shaft_shift=column*256-origin_x;
    for(int y=0;y<240;){
        int cy=floordiv(origin_y+y,240);
        int end=(cy+1)*240-origin_y;
        if(end>240)end=240;
        memset(shaft_rows+y,shaft_mask(column,cy,horiz),end-y);
        y=end;
    }
"""+mark)
old="            src = cell_source(cx, cy, rx >> 3, ty,"
assert s.count(old)==1
p.write_text(s.replace(old,"            src = !shaft_visible(ox-native_x0,oy) ? NULL : cell_source(cx, cy, rx >> 3, ty,"))
p=Path("metroid_ws_actors.c")
s=p.read_text()
old="            int r=(s->attr&0x80)?height-1-row:row;"
assert s.count(old)==1
s=s.replace(old,"""            if(!s->hud&&(s->x>=256||s->x<=-8)&&!shaft_visible(s->x,y))continue;
"""+old)
old="                if(!s->hud && s->x+col>=0"
assert s.count(old)==1
p.write_text(s.replace(old,"""                if(!s->hud&&!shaft_visible(s->x+col,y))continue;
"""+old)+'\n#include "shaft.h"\n')

# Draw decorative terrain before lighting and actors, outside gameplay masks.
p=Path("metroid_ws_render.c")
s=p.read_text()
old="    if(hd_ready)fx_room();"
assert s.count(old)==1
p.write_text(s.replace(old,"    if(shaft_fill_enabled)shaft_backdrop(out,out_w,out_h,native_x0);\n"+old))

# Use the same world column for standard terrain and fallback HD pixels.
p=Path("metroid_ws_render.c")
s=p.read_text()
old="const uint32_t *colors = pal[pb];"
assert s.count(old)==1
p.write_text(s.replace(old,"const uint32_t *colors = terrain_colors(wx,pb,pal[pb]);"))
