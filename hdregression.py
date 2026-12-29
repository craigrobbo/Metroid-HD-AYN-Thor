"""Desktop check. Usage after check.sh: python3 hdregression.py /path/to/MetroidHD.zip
Only the manifest and names are used. All cartridge code and pixels are synthetic.
"""
import sys, zipfile, tempfile, subprocess, struct, zlib, os
from pathlib import Path

def chunk(k,v):
    return struct.pack('>I',len(v))+k+v+struct.pack('>I',zlib.crc32(k+v))

def placeholder():
    return (b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',16,16,8,6,0,0,0))
            +chunk(b'IDAT',zlib.compress(bytes(16*65)))+chunk(b'IEND',b''))

def mmc3(cart):
    p=bytearray(cart)
    p[4:7]=bytes([2,1,0x40])
    prg=p[16:16+16384]
    # Mask interrupts, enable PRG RAM, clear nametables for repeatable blank tiles.
    init=bytes.fromhex("78 a9 80 8d 01 a0 a9 00 8d 00 20 8d 01 20 2c 02 20 10 fb 2c 02 20 10 fb 8d 06 20 8d 06 20 a2 00 a0 30 8d 07 20 ca d0 fa 88 d0 f7")
    prg[:0]=init
    last=prg.rindex(0x4c,0,300)
    prg[last+1]+=len(init)
    prg[last+2]=0xe0
    bank=prg[:8192]
    bank[-6:]=bytes([0,224])*3
    return p[:16]+bytes(24576)+bank+bytes(8192)

with zipfile.ZipFile(sys.argv[1]) as z, tempfile.TemporaryDirectory() as d:
    root=Path(d)
    hd=root/'HdPacks/Game'
    hd.mkdir(parents=True)
    if z.getinfo('hires.txt').file_size>64*1024*1024:
        raise ValueError("Unexpected manifest size")
    (hd/'hires.txt').write_bytes(z.read('hires.txt'))
    for name in z.namelist():
        if name.lower().endswith('.png'):
            dest=(hd/name).resolve()
            if hd not in dest.parents:raise ValueError(name)
            dest.parent.mkdir(parents=True,exist_ok=True)
            dest.write_bytes(placeholder())
    rom=Path('app/assets/Probe.nes').read_bytes()
    for cart in [rom,mmc3(rom)]:
        (root/'Game.nes').write_bytes(cart)
        subprocess.run(['./testcase',d,'512'],env=dict(os.environ,FULL_TEST='1'),check=True)
