from pathlib import Path
def insert(file,after,extra):
 p=Path(file)
 s=p.read_text()
 assert s.count(after)==1
 p.write_text('#include "hd.h"\n'+s.replace(after,after+'\n'+extra))
insert('metroid_ws_render.c','    s_native_x0 = native_x0;', '    hd_begin(origin_x,origin_y,out_w);')
insert('metroid_ws_render.c','                int px0 = rx & 7;', '                hd_background(ox,oy,span,px0,fine_y,tile,pb,lo,hi,colors);')
insert('metroid_ws_actors.c','int chr=base+tile*16+(r&7);uint8_t lo=g_chr_ram[chr],hi=g_chr_ram[chr+8];','            hd_sprite(x,y,r&7,tile,s->attr,s->hud,s->x,opaque,lo,hi);')
