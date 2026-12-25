"""Forest bed and sync effects synthesized offline from the shot clock."""
import math,random,array,wave,json
from pathlib import Path
from math import sin,pi,exp
sr=24000
rng=random.Random(2042)
data=json.loads(Path('timeline.json').read_text())
t=[x['start'] for x in data]+[data[-1]['end']]
duration=t[-1]
hits=[(2.39,.113,.32),(66.97,.12,.044),(74.1,.13,.04),(97.6,.28,.092),(173,.16,.057),(280.35,.32,.18),(284,.114,.23),(287.3,.18,.13),(405.06,.127,.34)]+[(284+i*.55,.094,.15) for i in range(29)]
bed=array.array('f',[0])*math.ceil(duration*sr)
lo=hi=0
for i in range(len(bed)):
 x=i/sr
 n=rng.random()*2-1
 lo+=.023*(n-lo);hi+=.22*(n-hi)
 bed[i]=(.087*lo+.009*hi)*(.73+.13*sin(.71*x)+.11*sin(1.493*x))*(.19 if 29<x<48 else .91)
for start,tau,level in hits:
 b=0
 for i in range(round(start*sr),min(len(bed),round((start+tau*5)*sr))):
  x=i/sr-start;n=rng.uniform(-1,1);b+=.12*(n-b)
  y=(.37*b+.33*n if tau<.03 else b+.03*n)
  if start>280 or start==2.39:y=.48*sin(2*pi*x*(87-47*x))*exp(-10*x)+.71*b
  bed[i]+=y*level*exp(-x/tau)*min(1,840*x)
for j in range(76):
 start=.45+rng.random()*(duration-2)
 if 29<start<48 or start>488 or start<7:continue
 tone=rng.uniform(1200,3280); vol=rng.uniform(.002,.011)
 for k in range(rng.randint(2,5)):
  width=rng.uniform(.075,.26)
  for i in range(int(start*sr),min(len(bed),int((start+width)*sr))):
   x=i/sr-start;u=x/width
   bed[i]+=vol*sin(pi*u)**2*sin(2*pi*x*(tone+150*u-390*u*u))
  start+=width+.062
for onset in (277.1,320.3,341.09,364.48):
 for j in range(int(.42*sr)):
  x=j/sr;phi=2*pi*x*(384-405*x+14*sin(42*x)); bed[round(onset*sr)+j]+=.135*min(1,x*180)*exp(-8*x)*(sin(phi)+.65*sin(2*phi)+.31*sin(3*phi)+.4*rng.uniform(-1,1))
with wave.open('forest.wav','wb') as f:
 f.setparams((1,2,sr,0,'NONE','NONE'))
 for j in range(0,len(bed),sr):
  f.writeframes(array.array('h',(int(31200*v*min(1,(i+j)/4800,(len(bed)-i-j)/7300)) for i,v in enumerate(bed[j:j+sr]))).tobytes())
