# Standalone, original compatibility fixture for the Atlas desktop tests.
from pathlib import Path
import struct,zlib,hashlib
def chunk(k,v):return struct.pack('>I',len(v))+k+v+struct.pack('>I',zlib.crc32(k+v))
def fixture(root):
 root=Path(root)
 root.mkdir(parents=True,exist_ok=True)
 rom=Path('app/assets/Probe.nes').read_bytes()
 (root/'Game.nes').write_bytes(rom)
 hd=root/'HdPacks/Game'
 hd.mkdir(parents=True,exist_ok=True)
 raster=(b'\0'+bytes([30,100,220,255])*16)*16
 (hd/'HudGraphics.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raster))+chunk(b'IEND',b''))
 (hd/'test.ips').write_bytes(b'PATCH\x00\x38\x00\x00\x01\x77EOF')
 (hd/'hires.txt').write_text('<ver>108\n<scale>2\n<img>HUDGraphics.png\n'+''.join(f'<tile>0,{i:02X},00000000,0,0,1,Y\n' for i in range(256))+'<patch>test.ips,'+hashlib.sha1(rom).hexdigest()+'\n')
if __name__=='__main__':fixture('mixedcase')
