# Original NROM diagnostics. Cycle background in vblank, read controller A,
# set map telemetry and change X with left and right.
from pathlib import Path
p=bytearray()
def emit(s):p.extend(bytes.fromhex(s))
emit('78 d8 a2 ff 9a e8 8e 00 20 8e 01 20 86 1d 86 52 86 53 86 54 a9 03 85 1e a9 0e 85 50 a9 0c 85 4f a9 30 8d 07 01 a9 00 8d 06 01')
emit('a9 02 8d 77 68 a9 03 8d 78 68 a9 05 8d 79 68 a9 0a 8d 7a 68')
emit('a9 01 8d 7b 68 a9 00 8d 7c 68 a9 02 8d 86 68 a9 4e 8d 87 68 a9 10 8d 88 68')
loop=len(p)
emit('2c 02 20 10 fb a9 01 8d 16 40 a9 00 8d 16 40 ad 16 40 29 01 85 51')
emit('a2 05 ad 16 40 ca d0 fa ad 16 40 29 01 85 53 ad 16 40 29 01 85 54')
emit('e6 52 a5 52 29 07 d0 0d a5 50 38 e5 53 18 65 54 29 1f 85 50 ea')
emit('a9 00 8d 01 20 a9 3f 8d 06 20 a9 00 8d 06 20 a5 52 4a 4a 4a 4a 29 03 09 11 a6 51 f0 02 a9 2a 8d 07 20 a9 00 8d 06 20 8d 06 20 a9 0a 8d 01 20')
p.extend([0x4c,loop,128])
p.extend(bytes(16378-len(p))+bytes([0,128])*3)
Path('assets/Probe.nes').write_bytes(b'NES\x1a\x01\x01'+bytes(10)+p+bytes(8192))
Path('assets/hires.txt').write_text('<ver>108\n<scale>2\n')
