"""Build non-pixel lookup tables for on-device HD pack conversion."""
import io, re, struct, sys, zipfile
from pathlib import Path
out=Path('assets')
with (out/'textures.bin').open('rb') as f:
 magic,n,m=struct.unpack('<4sII',f.read(12))
 assert magic==b'HDS4' and n==49718
 f.seek(0)
 (out/'lookup.dat').write_bytes(f.read(12+n*16))
z=zipfile.ZipFile(sys.argv[1])
if 'OpenMeMetroidHD/MetroidHD.zip' in z.namelist():
 z=zipfile.ZipFile(io.BytesIO(z.read('OpenMeMetroidHD/MetroidHD.zip')))
with (out/'streams.txt').open('w') as f:
 for kind,num,name in re.findall(r'^<(bgm|sfx)>0,(\d+),([^\r\n]+)',z.read('hires.txt').decode('utf-8-sig'),re.M):
  print(int(num)+(1 if kind=='bgm' else 32),name.lower(),sep='|',file=f)
