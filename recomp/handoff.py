from pathlib import Path
p=Path("metroid_ws_render.c")
s=p.read_text()
mark="int met_render_camera(int *origin_x, int *origin_y, int *horizontal) {"
assert s.count(mark)==1
s=s.replace(mark,'''// A bank swap clears the departing room's logical slot before its last
// scanlines scroll away. Reconstruct only its camera and live PPU source.
// Do not populate the destination area's terrain cache with the old room.
static int lift_source(int nt,int *cx,int *cy){
    int other=nt^1;
    if(g_ram[MET_Elevator_status]<7 || g_ram[MET_Elevator_status]>9 ||
       (g_ram[MET_ScrollDir]&2) || s_cells.cell_x[nt]>=0 ||
       s_cells.cell_x[other]<0 || s_cells.cell_y[other]<0)return 0;
    *cx=s_cells.cell_x[other];
    *cy=s_cells.cell_y[other]+((g_ram[MET_Elevator_data0F]&0x80)?1:-1);
    return 1;
}
'''+mark)
mark='    if (s_cells.cell_x[cur] < 0) return 0;'
assert s.count(mark)==1
s=s.replace(mark,'''    if (s_cells.cell_x[cur] < 0) {
        int x,y;
        if(!lift_source(cur,&x,&y))return 0;
        if(origin_x)*origin_x=x*256+g_ram[MET_ScrollX];
        if(origin_y)*origin_y=y*240+g_ram[MET_ScrollY];
        if(horizontal)*horizontal=0;
        return 1;
    }''')
mark='    int nt, idx;\n\n    if (cx < 0'
assert s.count(mark)==1
s=s.replace(mark,'''    int nt, idx;
    if(native_pixel && g_ram[MET_Elevator_status]>=7){
        int x,y;
        for(nt=0;nt<2;nt++)if(lift_source(nt,&x,&y)&&x==cx&&y==cy)
            return &g_ppu_nt[nt*1024];
    }

    if (cx < 0''')
p.write_text(s)
p=Path("generated/game_cyc_b1D.c")
s=p.read_text()
mark='v = cpu_ram_read_value(0xD260, ea, v);'
assert s.count(mark)==4
p.write_text('extern void hds_fire(unsigned);\n'+s.replace(mark,mark+' hds_fire(cpu.y);'))
