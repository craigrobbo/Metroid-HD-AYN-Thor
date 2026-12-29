"""At 43 NES pixels of motion, one complete HD margin moves inside the
normal playfield on each side. Compare both with a 1:1 scrolling backdrop.
"""
from pathlib import Path
import sys
a,b=[Path(arg).read_bytes() for arg in sys.argv[1:]]
assert len(a)==len(b)==684*480*4
for side in [0,512]:
 for y in range(480):
  j=4*(y*684+side)
  assert a[j+344:j+688]==b[j:j+344], (side,y)
print('Both margins matched the centre over 82,560 pixels')
