// Only the shaft's own doors grant a view into a neighbouring cell.
// Bit 0 is right, bit 1 is left, matching the cartridge's door slots.
unsigned shaft_doors(int cx,int cy){
 if((unsigned)cx>=32||(unsigned)cy>=32||g_current_bank<1||g_current_bank>5)return 0;
 unsigned mask=0;
 uint16_t p=room_objects(cx,cy);
 for(int n=0;p&&n<64&&rom(p)!=0xff;n++){
  int kind=rom(p)&15,size=room_object_size(kind);
  if(!size)break;
  if(kind==2)mask|=1u<<((rom(p+1)>>4)&1);
  p+=size;
 }
 const MetWsCells *cells=met_render_cells();
 for(int slot=0x80;slot<=0xb0;slot+=16){
  int base=MET_Objects_0_status+slot,nt=g_ram[base+12]&1;
  if(g_ram[base]&&g_ram[base]<=6&&cells->cell_x[nt]==cx&&cells->cell_y[nt]==cy)
   mask|=1u<<((slot>>4)&1);
 }
 return mask;
}

// Only reuse sprites already submitted by the game. Never spawn or update
// additional actors because the lower view was enabled.
void hds_field_actors(uint32_t *dst,int rows){
#ifdef METROID_CYCLE
 if(!s_visible_valid||(g_ppuctrl&0x20))return;
 for(int n=(int)s_visible_count-1;n>=0;n--){
  const Sprite *s=s_visible+n;
  if(!s->hud&&s->y>232&&s->y<240+rows&&s->x>-8&&s->x<256)
   hds_field_sprite(dst,rows,s->x,s->y-240,s->tile,s->attr);
 }
#endif
}
