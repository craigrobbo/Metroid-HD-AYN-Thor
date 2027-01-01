from pathlib import Path
for bank,sites in [('1D',('D626','D62B')),('1F',('FB01',))]:
 p=Path('generated/game_cyc_b'+bank+'.c')
 s=p.read_text()
 for site in sites:
  mark=f'v = cpu_ram_read_value(0x{site}, ea, v);'
  assert s.count(mark)==4
  s=s.replace(mark,mark+' v=hds_read(ea,v);')
 p.write_text('extern unsigned char hds_read(unsigned,unsigned char);\n'+s)
p=Path('metroid_ws_actors.c')
s=p.read_text()
mark='        for(int row=0;row<height;row++) {'
assert s.count(mark)==1
p.write_text(s.replace(mark,'''        if(!tall&&!s->hud&&(s->tile==0x5e||s->tile==0x5f)&&
           hds_rocket(out,width,native_x0,x,sy,s->tile,s->attr,opaque,g_chr_ram+base))continue;
'''+mark))
