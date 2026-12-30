"""Regression checks for the HD 2.0 early exit, door scroll and fade."""
from pathlib import Path
import sys
ref,early,door,scroll,fade=[Path(f).read_bytes() for f in sys.argv[1:]]
assert all(len(f)==684*480*4 for f in [ref,early,door,scroll,fade])
assert door==scroll, 'Door pages disagree with normal rendering'
assert not any(fade[i] for i in range(len(fade)) if i%4!=3), 'Incomplete fade'
changed=[0,0]
for i in range(0,len(ref),4):
 if ref[i:i+4]!=early[i:i+4]:
  y,x=divmod(i//4,684)
  assert 192<=y<208 and (46<=x<78 or 630<=x<662)
  changed[int(x>=630)]+=1
assert min(changed)>0
print('Early exit on both sides, door scroll and full-width fade passed')
