"""Compile terrain-only map previews locally with the same decoder as gameplay."""
from pathlib import Path
import subprocess,struct,tempfile
from PIL import Image
source=Path('metroid_ws_render.c').read_text()
decoder=source[source.index('#define DEC_BASE'):source.index('/* ---- world model')]
with tempfile.TemporaryDirectory() as d:
 tool=d+'/decode'
 subprocess.run(['cc','-x','c','-O2','-o',tool,'-'],check=True,input=('''
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define MET_CELL_BYTES 1024
#define WORLDMAP_OFF 0
#define MET_MAP_W 32
static uint8_t g_sram[1],bank[16384];
static int rom8(unsigned a){return bank[a&16383];}
static int rom16_zpy(unsigned a,int y){return rom8(a+y)+256*rom8(a+y+1);}
#define ram16(x) rom16_zpy(0x959a,x)
enum {MET_AreaPointers_RAM_RoomPtrTable=0,MET_AreaPointers_RAM_StructPtrTable=2,MET_AreaPointers_RAM_MetatileDefs=4};
'''+decoder+'''
int main(void){
 uint8_t buf[1024];
 while(fread(bank,1,sizeof bank,stdin)==sizeof bank){
  int count=(ram16(2)-ram16(0))/2;
  if(count<1||count>64)return 1;
  for(int i=0;i<64;i++){
   g_sram[0]=i;memset(buf,255,sizeof buf);
   if(i<count)dec_decode_cell(0,0,buf);
   fwrite(buf,1,1024,stdout);
  }
 }
}
''').encode())
 rom=Path('user.nes').read_bytes()
 cells=subprocess.check_output([tool],input=rom[16400:16+6*16384])
with open('assets/textures.bin','rb') as f:
 magic,n,m=struct.unpack('<4sII',f.read(12))
 entries=list(struct.iter_unpack('<4BIHHI',f.read(n*16)))
 tiles=f.read(m*1024)
art={}
for b,t,flip,phase,p,period,start,i in entries:
 if flip or start or b%6!=4:continue
 im=Image.frombytes('RGBA',(16,16),tiles[i*1024:i*1024+1024])
 if im.getbbox():
  im=im.resize((4,4),Image.Resampling.BOX)
  art.setdefault((b,t,None),im)
  art[b,t,p]=im
with open('assets/atlas.bin','wb') as f:
 for region,(bank,b) in enumerate([(1,4),(2,10),(4,22),(5,28),(3,16),(1,4)]):
  for room in range(64):
   k=((bank-1)*64+room)*1024
   buf=cells[k:k+1024]
   out=Image.new('RGB',(128,120),(1,5,18))
   for j,t in enumerate(buf[:960]):
    if t==255:continue
    x,y=j%32,j//32
    slot=(buf[960+y//4*8+x//4]>>((y&2)*2+(x&2)))&3
    key=0xf22121c if region==0 else [0xf201000,0xf281917,0xf271107,0xf281617][slot] if region==5 else None
    tile=art.get((b,t,key)) or art.get((b,t,None))
    if tile:out.paste(tile,(x*4,y*4),tile)
   f.write(out.tobytes())
