import numpy as np,rasterio as rio,glob,cv2
a=np.zeros((4480,6400),np.uint16)
for f in glob.glob('*/*tif'):
 s=rio.open(f);l,b,r,t=s.bounds
 x,y=round((l+94)*320),round((50-t)*448)
 m=s.read(1,out_shape=(round((t-b)*448),round((r-l)*320)),resampling=rio.enums.Resampling.bilinear)
 m[(m<-430)|(m>0)]=0
 print(f,x,y,m.min())
 z=a[y:y+len(m),x:x+m.shape[1]]
 np.maximum(z,(-m*100).astype('uint16')[:len(z),:z.shape[1]],out=z)
cv2.imwrite('depth.png',a)
from PIL import Image
a=np.array(Image.open('superior_lld/superior_lld.tif').crop((2640,1200,5640,2280)))
Image.fromarray(np.uint16(np.clip(a+500,0,1000)*60)).save('isle.png')
