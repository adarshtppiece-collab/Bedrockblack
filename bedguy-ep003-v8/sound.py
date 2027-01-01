"""Deterministic natural/mechanical SFX only. No narration or music."""
import json,math,sys,wave
from pathlib import Path
import numpy as np
from scipy.signal import butter,sosfilt
ROOT=Path(__file__).parent
beats=json.loads((ROOT/'cues.json').read_text())
sr=24000
n=math.ceil(beats[-1]['end']*sr)
rng=np.random.default_rng(23003)
# Filtered independent noise streams. Natural wind, rain, ripple, engine, tread, locomotives.
def band(lo,hi):
 a=rng.standard_normal(n,dtype=np.float32)
 sos=butter(2,[lo,hi],btype='bandpass',fs=sr,output='sos')
 b=sosfilt(sos,a).astype('float32');return b/max(1e-5,float(np.std(b)))
t=np.arange(n,dtype=np.float32)/sr
def env(ids,attack=.7):
 a=np.zeros(n,np.float32)
 for i in ids:
  b=beats[i];start=max(0,int((b['start']-attack)*sr));end=min(n,int((b['end']+attack)*sr))
  tt=t[start:end];q=np.minimum(np.clip((tt-b['start']+attack)/attack,0,1),np.clip((b['end']+attack-tt)/attack,0,1))
  a[start:end]=np.maximum(a[start:end],q*q*(3-2*q))
 return a
geo=[3,4,7,8,13,14,15,16,18,19,20,34,35,37,45,48,71,72,73,78,80,82,88,89,95]
water=[0,17,32,33,34,35,36,40,41,42,43,46,53,55,56,57,58,93,96,97,98,103,104]
rain=[0,10,17,22,27,30,32,33]
farm=[5,6,25,26,28,29,30,31,59,60,61,62,63,64,65,66,83]
industry=[67,68,69,70,74,75,76,77,79,81,84,85,86,87,90,91,92,93,94,99]
out=band(50,440)*(.019*(1-env(geo))+.002)
out+=band(450,2600)*.006*(1-env(geo))
out+=band(140,1600)*env(water)*(.020+.009*np.sin(t*2.1)**2)
out+=band(1800,10000)*env(rain)*.027
out+=band(45,155)*env(industry)*.026
out+=band(190,1300)*env(industry)*(.006+.010*np.sin(t*5)**2)
# Gravel footsteps, wheel clatter, pump and steam cyclic transients
pulse=np.exp(-((t*3.3)%1)*14)
out+=band(90,2900)*pulse*env([1,55,56,74,75,76])*.041
chuff=np.exp(-((t*2.8)%1)*7)
out+=band(90,750)*chuff*env([84,85,99])*.045
out+=band(280,2200)*np.exp(-((t*7.2)%1)*15)*env([84,85,99])*.015
out+=band(60,220)*np.exp(-((t*1.4)%1)*6)*env([52,59,60,79,81,93,94])*.018
# Slightly shifting stereo from independent high-frequency air, no artificial whooshes
side=band(800,4200)*.005*(1-env(geo))
fade=np.minimum(np.clip(t/.22,0,1),np.clip((t[-1]-t)/.7,0,1))
out*=fade;side*=fade
dest=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/'sfx.wav'
with wave.open(str(dest),'wb') as f:
 f.setnchannels(2);f.setsampwidth(2);f.setframerate(sr)
 for i in range(0,n,sr*20):
  s=np.stack([out[i:i+sr*20]+side[i:i+sr*20],out[i:i+sr*20]-side[i:i+sr*20]],axis=1)
  f.writeframes((np.clip(s,-.98,.98)*32767).astype('<i2').tobytes())
print(dest, n/sr)
