"""Build the shot clock from the approved text or word timestamps."""
import re,math,difflib,json,pathlib,sys
P=pathlib.Path
script=[line.strip() for line in P('script.txt').read_text().splitlines() if line.strip()]
assert len(script)==int(sys.argv[1]) if len(sys.argv)>1 else True
def clean(x):
 return re.sub('[^a-z0-9]','',x.lower().replace('2019','twentynineteen'))
starts=[];base='';times=[];t=.12
for i,line in enumerate(script):
 starts.append(len(base));base+=clean(line)
 times.append(t)
 t+=sum(.153+len(clean(x))*.04 for x in line.split())+.113*line.count(',')+(.35 if line[-1] in '.?' else 0)
 if i==1:t+=4.65
 if i==2:t+=.28
times[0]=0
f=P('timestamps.txt')
if f.exists():
 raw='';anchors=[];last=0
 def ms(x):
  a,b,c=x.replace(',','.').split(':');return int(a)*3600+int(b)*60+float(c)
 for line in f.read_text(encoding='utf-8-sig').splitlines():
  match=re.search(r'\[([\d:.,]+)\s*-->\s*([\d:.,]+)\](.*)',line)
  if not match: continue
  a,b,word=match.groups();a,b=ms(a),ms(b);word=clean(word)
  if b<a or a<last-.35:raise SystemExit('Timestamp ordering error: '+line)
  last=b;raw+=word
  anchors.extend(a+(b-a)*i/len(word) for i in range(len(word)))
 m=difflib.SequenceMatcher(None,base,raw,autojunk=False)
 if m.ratio()<.84:raise SystemExit('Low transcript match. Use Tiger Part 1 word timestamps.')
 import bisect
 links={0:0,len(base):last}
 for a,b,n in m.get_matching_blocks():
  for i in range(n):links[a+i]=anchors[b+i]
 keys=sorted(links)
 def when(k):
  if k in links:return links[k]
  i=bisect.bisect(keys,k);a,b=keys[i-1:i+1]
  return links[a]+(links[b]-links[a])*(k-a)/(b-a)
 times=[when(x) for x in starts];times[0]=0;t=last
 print('Transcript alignment',round(m.ratio(),4))
else: print('PROVISIONAL voice pacing, no timestamps.txt')
frames=math.ceil(t*30-1e-6);times.append(frames/30)
if min(b-a for a,b in zip(times,times[1:]))<.05:raise SystemExit('Merged cues. Check timestamp file.')
data=[dict(id=i,start=round(times[i],4),end=round(times[i+1],4),line=l) for i,l in enumerate(script)]
P('timeline.json').write_text(json.dumps(data,indent=2))
P('clock.inc').write_text('const double at[]={'+','.join(map(str,times))+'};\n')
P('frames.txt').write_text(str(frames))
for d in data: print('%3d %6.2f'%(d['id'],d['start']),d['line'][:34])
print(len(script),len(' '.join(script).split()),frames,t)
