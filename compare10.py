"""Check two margin sprites and one straddling the left seam."""
from pathlib import Path
import sys
a,b=[Path(arg).read_bytes() for arg in sys.argv[1:]]
assert len(a)==len(b)==684*480*4
def block(frame,x,y,width):
 return b''.join(frame[(i*684+x)*4:(i*684+x+width)*4] for i in range(y,y+16))
expected=bytearray(a)
for left,top in [(46,192),(630,192),(78,224)]:
 solid=block(b,left,top,16)
 assert solid==solid[:4]*256 and solid!=block(a,left,top,16)
 art=block(b,left+16,top,16)
 assert art!=block(a,left+16,top,16) and len(set(art))>4
 for y in range(top,top+16):
  i=(y*684+left)*4
  expected[i:i+128]=b[i:i+128]
assert expected==b
print('Both margins and the seam passed. No pixels outside the sprites changed.')
