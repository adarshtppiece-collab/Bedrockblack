import numpy as np,struct
from pathlib import Path
def read(p):
 b=p.read_bytes(); n,m,c,w,h=struct.unpack_from('5i',b); off=20+n*8+m*4+w*h*3
 return np.frombuffer(b[off:],np.float32).reshape(-1,3).copy(),np.frombuffer(b[20+n*8:20+n*8+m*4],np.int32).reshape(-1,3).copy()
def write(p,v,f,cols):
 # per-face palette, split just where necessary; smooth mesh geometry is unchanged.
 n=len(v);palette=np.array([[36,38,40],[69,74,77],[128,132,128],[176,177,163],[115,81,35],[161,115,49],[191,158,88],[36,41,45],[89,91,92],[149,150,151],[226,215,180],[63,52,36]],np.uint8)
 # exact UV texel coordinates; avoid wrap at 1
 palette=np.concatenate([palette,palette[-1:]])
 uv=np.c_[cols/(len(palette)-1),np.zeros(n)].astype('f')
 with open(p,'wb') as o:
  o.write(struct.pack('5i',n,f.size,1,len(palette),1));o.write(uv.tobytes());o.write(f.astype('i').tobytes());o.write(palette.tobytes());o.write(v.astype('f').tobytes())
for i in range(1,11):
 p=Path(f'df_{i:02}.bin');v,f=read(p)
 x,y,z=v.T
 if i in (1,2):
  # ground skids and framework dark, exposed titanium/aluminum skin; warm MLI on enclosed core only.
  c=np.full(len(v),2);c[(abs(x)>.79)|(y<.25)]=0
  c[(abs(x)<.76)&(y>.28)&(y<1.10)]=2
  c[(abs(x)<.69)&(y>1.12)&(y<1.50)]=5
  c[(abs(x)<.64)&(y>=1.50)]=7
  c[(y>.53)&(y<1.13)&(abs(x)>.66)&(abs(x)<.86)]=1
  c[(abs(x)<.60)&(y>.42)&(y<.76)&((z>2.05)|(z<-1.62))]=4
 elif i==5:c=np.full(len(v),3);c[y<-.04]=2
 elif i==6:c=np.full(len(v),1);c[y>.42]=3
 elif i>=7:
  rad=np.hypot(x,z);c=np.where(rad>.23,0,np.where(rad>.10,1,2))
 else:c=np.full(len(v),2);c[abs(x)<.07]=1
 write(p,v,f,c)
 if i>=7:
  # Actual co-axial two rotors are vertically separated within the source stack.
  for k,mask in enumerate([f[:,0]>=0,f[:,0]>=0]):
   center=y[f].mean(1);mask=center>=0 if k==0 else center<0
   write(Path(f'df_{i:02}_{k}.bin'),v,f[mask],c)
