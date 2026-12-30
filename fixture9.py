"""Local rendering test. Requires the user's inner HD 2.0 pack, not a game ROM.
The early-cull regression runs two visibility routines from the local HD patch.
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
 area=int(os.getenv('TEST_AREA','0'))
 for a,b in [(0x253e,0x293e),(0x20000,0x34000),(0x44000,0x45000)]:
  image[a:b]=data[a:b]
 for bank,count in enumerate([88,46,21,37,42],1):
  a=bank*16384+0x159a
  image[a:a+6]=data[a:a+6]
  t=bank*16384+int.from_bytes(data[a:a+2],'little')-32768
  image[t:t+2*count]=data[t:t+2*count]
 if area:
  image[0x2700:0x2704]=bytes([1,2,3,4])
 raw=root/'tiles'
 raw.write_bytes(image)
 tables=subprocess.check_output([str(root/'rooms'),str(raw),str(area)])
 assert len(tables)==4096
 image[0x3d000:0x3d800]=tables[1024:3072]
 prog=bytearray()
 def emit(code):prog.extend(bytes.fromhex(code))
 emit('78 d8 a2 ff 9a a9 00 8d 00 20 8d 01 20 2c 02 20 10 fb 2c 02 20 10 fb')
 def store(addr,v):prog.extend([0xa9,v,0x8d,addr&255,addr>>8])
 for addr,val in ((0x8000,30),(0xa000,4),(0xc000,5)):
  for k in range(5):store(addr,(val>>k)&1)
 for addr,val in ((0x1d,0),(0x1e,3),(0x74,16+area),(0x49,1 if os.getenv("SHAFT") else 3),(0x50,4 if scroll else 3),(0x4f,14),(0xfd,scroll)):
  store(addr,val)
 store(0x56,1 if os.getenv('DOOR') else 0)
 if os.getenv('DOOR'):
  # Wrong map position forces the door renderer to use the live pages.
  store(0x50,31)
 store(0x2006,32);store(0x2006,0)
 for page in range(8):
  emit('a2 00 bd 00');prog.append(0xd0+page);emit('8d 07 20 e8 d0 f7')
 store(0x2006,63);store(0x2006,0)
 for k in range(4):
  for col in [15,34,18,28]:store(0x2007,col)
 emit('2c 02 20 10 fb')
 store(0x2000,0);store(0x2005,scroll);store(0x2005,0);store(0x2001,10)
 if os.getenv('EARLY'):
  # No stubs at either draw hook. Let the real 2.0 early exit reject
  # both actors before animation. The caller uses a nested JSR because
  # an invisible object unwinds one extra return address.
  for a,b in [(0x3f37f,0x3f3aa),(0x3dfdf,0x3e038)]:image[a:b]=data[a:b]
  image[0x3ea00:0x3ea04]=bytes.fromhex('20 7f f3 60')
  image[0x3eb02:0x3eb04]=bytes([0,232])
  image[0x3ec00:0x3ec02]=bytes([0,233])
  image[0x3e800:0x3e806]=bytes([64,8,8,10,11,255])
  image[0x3e900:0x3e904]=bytes([0,248,0,240])
  image[0x440a0:0x440b0]=bytes([255]*8+[0]*8)
  store(0x2006,63);store(0x2006,17)
  for v in (34,18,28):store(0x2007,v)
  store(0x2006,0);store(0x2006,0)
  for a,v in ((0x41,0),(0x42,235),(0x45,0),(0x46,236),(255,0),(252,0),(107,0),
              (0x4b,0),(0x400,96),(0x405,0),(0x6af4,1),(0x6af5,8),(0x6af6,8),
              (0x6af7,1),(0x6afb,1)):store(a,v)
 if os.getenv('PIECES'):
  # Stub both return sites with RTS. Test a rejected enemy on the left
  # and a rejected object on the right, including a mirrored HD tile.
  image[0x3de1e]=image[0x3ded5]=0x60
  image[0x3e800:0x3e806]=bytes([0,8,8,10,11,255])
  image[0x3e900:0x3e904]=bytes([0,0,0,8])
  image[0x440a0:0x440b0]=bytes([255]*8+[0]*8)
  store(0x2006,63);store(0x2006,17)
  for v in (34,18,28):store(0x2007,v)
  store(0x2006,0);store(0x2006,0)
  for a,v in ((0,0),(1,232),(2,0),(3,233),(4,0),(5,64),(6,1),(10,96),(17,3),(255,0),(252,0),(107,0)):store(a,v)
 loop=len(prog)
 if os.getenv('EARLY'):
  emit('2c 02 20 10 fb a2 00')
  store(0x401,236);emit('20 00 ea')
  store(0x401,16);emit('20 00 ea')
  store(0x4014,2)
  store(0x2005,0);store(0x2005,0)
 if os.getenv('PIECES'):
  emit('2c 02 20 10 fb a2 00')
  store(10,96)
  store(11,236);emit('20 1e de')
  store(11,16);emit('20 d5 de')
  store(10,112);store(11,252);emit("20 1e de")
  store(0x4014,2)
  store(0x2005,0);store(0x2005,0)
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
 if os.getenv('PIECES') or os.getenv('EARLY'):
  lines.append('<tile>0,40B,FF22121C,0,0,1,Y')
 if os.getenv("FADE"):
  name="DoorTransition5.png"
  (hd/name).write_bytes(z.read(name))
  lines.append("<background>"+name+",1,0,0,28,0,0")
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
