"""Pack private, unmodified Vorbis streams and raster data for native playback."""
import io,sys,struct,zipfile,re
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
z=zipfile.ZipFile(sys.argv[1])
if 'OpenMeMetroidHD/MetroidHD.zip' in z.namelist():
 z=zipfile.ZipFile(io.BytesIO(z.read('OpenMeMetroidHD/MetroidHD.zip')))
def layer(n):
 return Image.open(z.open(n+'.png')).convert('RGBA')
def pixels(im):
 return im.tobytes('raw','BGRA')
sky=layer('mmtitle').resize((852,480),Image.Resampling.LANCZOS)
logo=layer('mmtitletext5')
footer=layer('mmtitletextfooter')
def panel(withLogo):
 b=sky.copy()
 if withLogo:
  b.alpha_composite(logo,(170,0))
  b.alpha_composite(footer,(170,0))
 return pixels(b)
font=layer('Letters')
chars=[]
lower=ImageFont.truetype('DejaVuSansMono-Bold.ttf',20)
for i,ch in enumerate('0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz?-'):
 if i<36:
  x,y=i%16*16,i//16*16
  g=font.crop((x,y,x+16,y+16)).resize((20,24),Image.Resampling.NEAREST)
 else:
  g=Image.new('RGBA',(20,24))
  ImageDraw.Draw(g).text((10,17),ch,font=lower,anchor='ms',fill='white')
 chars.append(pixels(g))
blob=bytearray(512)+panel(False)+panel(True)+b''.join(chars)
for kind,index,name in re.findall(r'^<(bgm|sfx)>0,(\d+),([^\r\n]+)',z.read('hires.txt').decode('utf-8-sig'),re.M):
 idx=int(index)+(1 if kind=='bgm' else 32)
 if idx>=96:raise ValueError(name)
 data=z.read(name)
 assert data.startswith(b'OggS')
 struct.pack_into('<I',blob,idx*4,len(blob))
 blob+=struct.pack('<I',len(data))+data
blob[0:4]=b'HDSB'
Path('assets/media11.bin').write_bytes(blob)
print('private media bytes',len(blob))
