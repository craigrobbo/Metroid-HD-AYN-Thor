"""Compile matching HD 2.0 tile references into a private game texture cache."""
import sys,zipfile,re,struct,io
from pathlib import Path
from PIL import Image
if len(sys.argv)<2: sys.exit(0)
z=zipfile.ZipFile(sys.argv[1])
if 'OpenMeMetroidHD/MetroidHD.zip' in z.namelist():
 z=zipfile.ZipFile(io.BytesIO(z.read('OpenMeMetroidHD/MetroidHD.zip')))
names={x.lower():x for x in z.namelist()}
lines=z.read('hires.txt').decode('utf-8-sig').splitlines()
images=[l[5:].lower() for l in lines if l.startswith('<img>')]
if images[1]!='brinstarenvironmenttiles.png' or images[2]!='samuspower.png':raise ValueError('Expected HD 2.0 sheets')
def read(n):
 return Image.open(z.open(names[n])).convert('RGBA')
times={}
for l in lines:
 if l.startswith('<condition>') and ',frameRange,' in l:
  f=l[11:].split(',')
  if len(f)>=4 and f[2].isdigit() and f[3].isdigit():times[f[0]]=(int(f[2]),int(f[3]))
chosen={}
env={1,44,45,46,47,48,49}
actors={2,3,40,11,25,26,27,28,29,30,31,32,43,61,62}
for line in lines:
 if '<tile>' not in line:continue
 cond,s=line.split('<tile>',1)
 if not s.split(',')[0].isdigit():continue
 img,idx,pal,x,y,*_=s.split(',')
 sheet=int(img)
 if sheet not in env|actors or len(idx)>4:continue
 bank,t=divmod(int(idx,16),256)
 if bank==0:continue
 if sheet in env and bank not in (4,10,16,19,22,28):continue
 if sheet in actors and not (sheet==40 and t==0xa0 and bank==4) and bank not in (2,3,8,9,14,15,20,21,26,27):continue
 door_bg=sheet==40 and t==0xa0 and bank==4
 if sheet==40 and not door_bg and (bank!=2 or t not in (0xf,0x1f,0x2f,0x6a,0x6b,0x6c,4,0x30,0x3d,0x3e,0x4c,0x4e,0x75)):continue
 if not door_bg and sheet in (40,2,26,27,28,29,30,31,32,25):bank=255
 # The pack aliases zero-suit explosion tiles onto the ordinary purple Waver pair.
 if sheet==3 and bank==3 and t in (0xd0,0xd1) and pal.upper()=="FF152138":continue
 if sheet==3 and bank==3:bank=2
 if sheet in (11,43,61,62):bank={11:8,43:14,61:20,62:26}[sheet]
 if sheet in (44,):bank=16
 tokens=cond.strip('[]').split('&') if cond else []
 if any(v in cond for v in ('Dummy','AfterDamage','Glitch','DoorTransition','Appearing','PreJump','GamePaused','SamusDead','SamusDying','SamusDeath','JumpingShoot')):continue
 mask=val=phase=period=start=penalty=0
 for token in tokens:
  if token.lstrip('!') in ('hmirror','vmirror'):
   bit=1 if 'hmirror' in token else 2
   mask|=bit
   if not token.startswith('!'):val|=bit
  elif token.startswith('SamusVerticalPhase'):phase=int(token[-1])
  elif token in times:period,start=times[token]
  elif token not in ['!SamusObtainingItem','!SamusInsideADoor']:penalty+=1
 if sheet in env and penalty>1:continue
 for flip in range(4 if sheet in actors else 1):
  if flip&mask!=val:continue
  for v in ([phase] if phase else [1,2,3] if bank==255 and sheet not in (25,40) else [0]):
   key=bank,t,int(pal,16),flip,v
   priority=penalty*20+(2-mask.bit_count())+(0 if phase else 1)
   if key not in chosen or priority<chosen[key][0]:chosen[key]=priority,{}
   if priority==chosen[key][0]:chosen[key][1].setdefault((period,start),(sheet,int(x),int(y)))
# Unpatched Norfair uses a contiguous 2x2 rock block where the HD
# cartridge patch remaps two corners to different tile IDs.
for t in range(0x13,0x17):
 key=(10,t,0x0f311315,0,0)
 dx,dy=(t-0x13)%2,(t-0x13)//2
 source=chosen[(10,0x14,0x0f161104,0,0)][1]
 chosen.setdefault(key,(0,{k:(47,x-16+dx*16,y+dy*16) for k,(_,x,y) in source.items()}))
assets=Path('assets');assets.mkdir(exist_ok=True)
with (assets/'textures.bin').open('wb') as fp:
 fp.write(b'HDS4')
 entries=[]
 for key,(_,frames) in chosen.items():
  period=next(iter(frames))[0]
  for (p,start),tile in sorted(frames.items()):
   if p==period:entries.append((*key,p,start,tile))
 tiles=sorted(set(e[-1] for e in entries));ids={v:i for i,v in enumerate(tiles)}
 print(len(entries),'bindings',len(tiles),'tiles')
 fp.write(struct.pack('<II',len(entries),len(tiles)))
 for b,t,p,f,v,per,st,tile in entries:fp.write(struct.pack('<BBBBIHHI',b,t,f,v,p,per,st,ids[tile]))
 last=-1
 for i,x,y in tiles:
  if i!=last:
   im=read(images[i]);rgba=im.tobytes();last=i
  assert x>=0 and y>=0 and x+16<=im.width and y+16<=im.height,(i,x,y)
  for j in range(16):
   a=4*((y+j)*im.width+x)
   fp.write(rgba[a:a+64])
 for n in ['brinstar-blue','norfair1','kraid','tourian','ridley1','brinstar-gold']:
  im=read(n+'.png');assert im.size==(1536,1440)
  fp.write(im.tobytes())

 # Whole poses for the original cartridge's unpatched sprite layouts.
 def pose_bytes(strip):
  # Solid magenta is a marker for unused cells in the source sheets.
  return b''.join(
   b'\x00'*4 if rgba==(255,0,255,255) else bytes(rgba)
   for rgba in (strip.get_flattened_data() if hasattr(strip,'get_flattened_data') else strip.getdata()))
 for sheet in (2,26,29,30):
  im=read(images[sheet])
  for y in (0,128,256,384,832,960,1088,1216,1344,1472):
   strip=im.crop((0,y,640,y+64))
   fp.write(pose_bytes(strip))
  # Upward aim includes an extra row above the helmet.
  for y in (528,688):
   fp.write(pose_bytes(im.crop((0,y,640,y+80))))
 # The patch supplies a third sprite row for the Morph Ball. The unpatched
 # game only draws two. Extract complete frames and register the bottom edge.
 for sheet in (2,26,29,30):
  im=read(images[sheet])
  for x in range(0,256,32):
   frame=im.crop((x,2496,x+32,2544))
   ball=frame.crop(frame.getbbox())
   assert ball.size==(24,24)
   fp.write(pose_bytes(ball))

# Private address book for the Android importer. The v2.0 layout is
# fixed. Only pixel regions can be replaced, never native lookup tables.
with (assets/'hd-layout.txt').open('w') as out:
 offset=12+16*len(entries)
 def region(name,x,y,w,h,pose=False):
  global offset
  print(name,x,y,w,h,offset,int(pose),sep='|',file=out)
  offset+=w*h*4
 for i,x,y in tiles:region(images[i],x,y,16,16)
 for n in ['brinstar-blue','norfair1','kraid','tourian','ridley1','brinstar-gold']:
  region(n+'.png',0,0,1536,1440)
 for sheet in (2,26,29,30):
  for y in (0,128,256,384,832,960,1088,1216,1344,1472,528,688):
   region(images[sheet],0,y,640,80 if y in (528,688) else 64,True)
 for sheet in (2,26,29,30):
  im=read(images[sheet])
  for x in range(0,256,32):
   left,top,_,_=im.crop((x,2496,x+32,2544)).getbbox()
   region(images[sheet],x+left,2496+top,24,24,True)
 assert offset==(assets/'textures.bin').stat().st_size
