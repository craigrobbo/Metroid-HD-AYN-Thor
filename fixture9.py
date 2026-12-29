"""Local rendering test. Requires the user's inner HD 2.0 pack, not a game ROM.
Only data tables, texture tiles and a background are used. The test CPU code is original.
"""
import sys,zipfile,subprocess,os,tempfile
from pathlib import Path
z=zipfile.ZipFile(sys.argv[1])
patch=z.read('mmm.ips')
assert patch[:5]==b'PATCH'
data=bytearray(0x60010);i=5
while patch[i:i+3]!=b'EOF':
 off=int.from_bytes(patch[i:i+3],'big');n=int.from_bytes(patch[i+3:i+5],'big');i+=5
 if n:body=patch[i:i+n];i+=n
 else:n=int.from_bytes(patch[i:i+2],'big');body=patch[i+2:i+3]*n;i+=3
 assert off+n<=len(data) and len(body)==n
 data[off:off+n]=body
data=data[16:]
def make(root,scroll):
 hd=root/'HdPacks/Game'
 hd.mkdir(parents=True,exist_ok=True)
 # Only the room numbers, pointers and graphics for the fixture.
 image=bytearray(0x60000)
 for a,b in [(0x26fe,0x270e),(0x559a,0x55a0),(0x5fc2,0x6040),(0x20000,0x21000),(0x44000,0x45000)]:image[a:b]=data[a:b]
 raw=root/'tiles'
 raw.write_bytes(image)
 tables=subprocess.check_output([str(root/'rooms'),str(raw)])
 assert len(tables)==4096
 image[0x3d000:0x3d800]=tables[1024:3072]
 prog=bytearray()
 def emit(code):prog.extend(bytes.fromhex(code))
 emit('78 d8 a2 ff 9a a9 00 8d 00 20 8d 01 20 2c 02 20 10 fb 2c 02 20 10 fb')
 def store(addr,v):prog.extend([0xa9,v,0x8d,addr&255,addr>>8])
 for addr,val in ((0x8000,30),(0xa000,4),(0xc000,5)):
  for k in range(5):store(addr,(val>>k)&1)
 for addr,val in ((0x1d,0),(0x1e,3),(0x74,16),(0x49,3),(0x50,4 if scroll else 3),(0x4f,14),(0xfd,scroll)):
  store(addr,val)
 store(0x2006,32);store(0x2006,0)
 for page in range(8):
  emit('a2 00 bd 00');prog.append(0xd0+page);emit('8d 07 20 e8 d0 f7')
 store(0x2006,63);store(0x2006,0)
 for k in range(4):
  for col in [15,34,18,28]:store(0x2007,col)
 emit('2c 02 20 10 fb')
 store(0x2000,0);store(0x2005,scroll);store(0x2005,0);store(0x2001,10)
 loop=len(prog)
 if os.getenv("SCROLL_TEST"):
  # Advance on vblank so the decoder must follow coarse and fine scroll.
  emit('2c 02 20 10 fb e6 fd a5 fd 8d 05 20 a9 00 8d 05 20')
 prog.extend([0x4c,loop&255,0xc0+(loop>>8)])
 image[0x3c000:0x3c000+len(prog)]=prog
 image[0x3fffa:0x40000]=bytes([0,192])*3
 (root/'Game.nes').write_bytes(b'NES\x1a\x10\x10\x13'+bytes(9)+image)
 for name in ['brinstar-blue.png','BrinstarEnvironmentTiles.png']:(hd/name).write_bytes(z.read(name))
 lines=['<ver>108','<scale>2','<img>BrinstarEnvironmentTiles.png','<background>brinstar-blue.png,1,1,0,4']
 for line in z.read('hires.txt').decode('utf-8-sig',errors='replace').splitlines():
  if '<tile>1,4' in line and ',0F22121C,' in line and (line.startswith('<tile>') or line.startswith('[BrinstarFrame1]')):
   lines.append('<tile>0,'+line.split('<tile>1,')[1])
 if os.getenv("FULL_WIDE"):
  for name in z.namelist():
   if name.lower().endswith(".png") and '/' not in name and '\\' not in name:
    (hd/name).write_bytes(z.read(name))
  lines=[l for l in z.read('hires.txt').decode('utf-8-sig').splitlines() if not l.startswith(('<patch>','<ogg>','<bgm>','<sfx>'))]
 (hd/'hires.txt').write_text('\n'.join(lines)+'\n')
if __name__=='__main__':
 with tempfile.TemporaryDirectory() as d:
  root=Path(d)
  subprocess.run(['g++','-std=c++17','room9.cpp','-o',str(root/'rooms')],check=True)
  make(root,int(sys.argv[2]))
  subprocess.run(['./testcase',str(root),'684'],env=dict(os.environ,WIDE_TEST='1',WIDE_DUMP=sys.argv[3]),check=True)
