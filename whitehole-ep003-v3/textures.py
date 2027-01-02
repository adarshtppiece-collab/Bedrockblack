from PIL import Image
from pathlib import Path
import struct
P=Path('assets')
def pack(n,img):
 img=img.convert('RGB'); w,h=img.size; Path(n).write_bytes(struct.pack('<2i',w,h)+img.tobytes())
for f,n in [('earth.jpg','earth'),('night.jpg','night'),('Full Res.webp','andromeda'),('6000x2143.webp','mosaic')]:
 pack(n+'.tex',Image.open(P/f))
for a,b in [('moon','moon'),('jupiter','jupiter'),('neptune','neptune'),('sun','sun'),('earth_clouds','cloud')]:
 f=P/'solar'/f'{a}_8k.jpg'; 
 if not f.exists(): f=P/'solar'/f'{a}.jpg'
 im=Image.open(f); im.thumbnail((4096,2048));pack(b+'.tex',im)
pack('red.tex',Image.open(P/'solar'/'sun.jpg'))
# Preserve Cassini data and prior survey raster; real star sky texture separate.
with open('saturn_globe.bin','rb') as f:
 n,m,c,w,h=struct.unpack('<5i',f.read(20));f.seek(20+n*8+m*4);a=f.read(w*h*3)
 Path('saturn.tex').write_bytes(struct.pack('<2i',w,h)+a)
pack('sky.tex',Image.open(P/'solar'/'stars_milky_way.jpg'))
