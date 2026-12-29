import numpy as np,wave,math
sr=48000; rng=np.random.default_rng(501)
out=np.zeros((334*sr,2),np.float32)
def fx(a,d,f,h,level,x=0,mode=''):
 n=int(sr*d);s=int(sr*a);u=np.arange(n)/n
 def noise(hz):
  m=max(3,int(hz*d));return np.interp(u,np.arange(m)/m,rng.normal(size=m))
 env=np.sin(np.pi*u)**2
 v=noise(f)-noise(h)*.4
 if mode=='tap':v=(.4*noise(f)+np.sin(6.283*f*u*d)+.24*np.sin(6.283*h*u*d))*np.exp(-u*9);env=np.minimum(1,u*120)
 if mode=='paper':v*=noise(32)
 if mode=='car':v+=.54*np.sin(6.28*d*(94*u-9*u*u));x=1.6*u-.8
 for i in range(2):out[s:s+n,i]+=v*env*level*(1+(2*i-1)*x)*.65
for a,b in [(0,6.48),(10.65,32),(49,54.68),(76,79.48),(104.7,111.5),(115.83,124),(133,162.5),(217,219),(251.6,273),(287.4,292.4),(319,321),(323.4,326.6)]:
 fx(a,b-a,410,102,.011);fx(a,b-a,1200,120,.003)
for a in [1.4,4.7,12,22,26,77,107,116,136,142,159,252,270,288,319,324]:
 for j in range(2):
  u=np.arange(8100)/sr;v=.013*np.sin(6.28*(2540*u+3700*u*u))*np.sin(np.pi*u/.16875)**2
  s=int((a+j*.216)*sr);out[s:s+len(u)]+=v[:,None]
for a in [0,49,133.15,145,147.7,151.2,154.5]:fx(a,4.8,540,1780,.048,0,'car')
for a in [14.4,18.91,32,36.75,40.6,45,54.8,64,69,100,111.5,124,162.5,168,173,188,198.6,217,219,226.6,237.3,246.2,262,273.3,281,292.4,299,304,307.4,310.4,321]:fx(a,.56,5400,1000,.049,.1,'paper')
for a in [81.14,92.23,98.33,112.4,217.2,228.22,258,322.64]:
 fx(a,.15,325,560,.13,0,'tap')
for a,n,d in [(27,9,.52),(93.3,8,.37),(105,18,.355),(154,14,.36),(269.6,11,.32),(307.5,8,.35)]:
 for j in range(n):fx(a+j*d,.175,110+12*(j%2),290,.083,(-1)**j*.23,'tap')
fx(259.4,2.25,150,74,.049)
for a in [96.6,97.44,98.08,326.8,327.7,328.8,330.3,332]:
 for j in range(5):fx(a+j*.094,.065,480+rng.integers(180),2277,.074,0,'tap')
for j in range(10):fx(262+j*.62,.21,183,639,.13,.25,'tap')
for a in range(0,334,2):
 n=2*sr;u=np.arange(n)/sr
 for j in range(2):out[a*sr:a*sr+n,j]+=.00048*rng.normal(size=n)+.0018*np.interp(u,np.arange(2001)/1000,rng.normal(size=2001))*np.sin(np.pi*u/2)**2
with wave.open('fx.wav','wb') as w:
 w.setparams((2,2,sr,0,'NONE',''));w.writeframes((np.clip(out*2,-.87,.87)*32767).astype('<i2').tobytes())
