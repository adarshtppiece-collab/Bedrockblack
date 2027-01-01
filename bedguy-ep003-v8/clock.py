import re,json, pathlib,math
ROOT=pathlib.Path(__file__).parent
D=[266.919125,367.882438]
def stamp(s):
 h,m,sec=s.split(':');return int(h)*3600+int(m)*60+float(sec)
beats=[];offset=0
for n,d in enumerate(D,1):
 txt=(ROOT/'data'/f'bed_v3_p{n}_timestamps.txt').read_text()
 words=[]; start=None
 for s,e,w in re.findall(r'\[([^\]]+) --> ([^\]]+)\][ \t]*([^\n]*)',txt):
  w=w.strip()
  if not w:continue
  if start is None:start=stamp(s)+offset
  words.append(w)
  if w.endswith('.'):
   beats.append(dict(start=round(start,6),end=round(stamp(e)+offset,6),anchor=' '.join(words),part=n));words=[];start=None
 assert not words
 offset+=d
beats[0]['start']=0
for i,b in enumerate(beats):b['id']=i;b['end']=beats[i+1]['start'] if i+1<len(beats) else sum(D)
(ROOT/'cues.json').write_text(json.dumps(beats,indent=2))
(ROOT/'cues.inc').write_text('const float cue[]={'+','.join(f'{b["start"]:.6f}f' for b in beats)+f',{sum(D):.6f}f'+'};\n')
(ROOT/'frames.txt').write_text(str(math.ceil(sum(D)*30))+'\n')
for b in beats:print(b['id'],round(b['start'],2),b['anchor'])
