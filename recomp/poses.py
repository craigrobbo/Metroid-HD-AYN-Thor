"""Compile an optional user-supplied 4 x 24x32 transparent indexed pose strip."""
from PIL import Image
import sys
from pathlib import Path
im=Image.open(sys.argv[1]).convert("RGBA")
assert im.size==(96,32)
palette={(216,40,0):1,(252,152,56):2,(0,148,0):3}
pixels=[palette[(r,g,b)] if a else 0 for r,g,b,a in im.getdata()]
Path("user_poses.h").write_text("static const unsigned char user_pose[3072]={"+",".join(map(str,pixels))+"};\n")
if len(sys.argv)>2:
 hd=Image.open(sys.argv[2]).convert("RGBA")
 assert hd.size==(336,336)
 # First four rows alternate facing for Power and Varia.
 data=hd.tobytes()[:336*224*4]
 values=[hex(int.from_bytes(data[i:i+4],"little")) for i in range(0,len(data),4)]
 Path("user_hd.h").write_text("static const uint32_t user_hd[]={\n"+",\n".join(",".join(values[i:i+32]) for i in range(0,len(values),32))+"};\n")
