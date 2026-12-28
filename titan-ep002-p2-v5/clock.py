import re, json,hashlib,math
from pathlib import Path
p=Path('timestamps.txt')
def seconds(m,sec):return round(int(m)*60+float(sec),3)
rows=[(seconds(a,b),seconds(c,d),w) for a,b,c,d,w in re.findall(r'^\[00:(\d+):([\d.]+) --> 00:(\d+):([\d.]+)\](.*)$',p.read_text(),re.M)]
assert len(rows)==1710 and rows[-1][1]==597.44 and all(a<=b for a,b,w in rows)
beats='''0 Vid opening
6.72 Ligeia coast
23.92 surface skim
31.26 Cassini pass
38.32 approach the bays
56.42 aerial shoreline
64.24 uniform retreat
70 wave erosion
85.86 exposed promontories
103.76 radar change
130.88 haze ascent
141.71 grains settling
148.4 drift at meniscus
159.36 dense grains sink
165.04 accumulation
169.86 porous macro
175.44 trapped gas
180.8 afloat
188.24 infiltration
197.47 sinking
203.04 dissolved nitrogen
216.72 nucleation
224.66 rising bubbles
228.88 surface disturbances
239.12 calm sea
250.16 polar aerial
261.2 flyby
269.76 surface echo
272.16 floor echo
274.24 echo delay
283.76 transmission
299.36 optical surface
309.76 submerged reconstruction
314.72 rippled window
328.08 suspended grains
334.08 shelf descent
348.88 pressure depth
356.96 deep floor approach
364.48 scale model
371.84 sediment basin
377.92 settling grains
392 ice outcrops
402.8 inland valleys
420.96 crossing
428.48 Kraken
435.76 narrow passage
444.08 orbit model
461.52 flowing strait
477.92 bank current
491.36 Cassini T104
502.03 Moray echo
510.48 shelf edge
514.32 no echo
522.48 attenuation
536.4 descent estimate
552.24 paired scale models
562.96 unknown depth
580.16 reconstructed floor
586.96 ice crust'''.splitlines()
b=[(float(v.split()[0]),v.split(' ',1)[1]) for v in beats]+[(597.44,'')]
assert all(any(abs(a-t)<.002 for a,_,_ in rows) for t,_ in b[:-1])
Path('timeline.json').write_text(json.dumps([dict(start=t,end=e,action=name,whisper=''.join(w[2:] for a,_,w in rows if t<=a<e)) for (t,name),(e,_) in zip(b,b[1:])],indent=2))
Path('frames.txt').write_text('17924\n')
Path('clock.inc').write_text('const float AUDIO_END=597.44f;\n')
