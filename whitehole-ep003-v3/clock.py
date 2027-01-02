from pathlib import Path
import re,json,math,subprocess
p=Path(__file__).parent
def sec(t): 
 h,m,s=t.split(':');return int(h)*3600+int(m)*60+float(s)
raw=(p/'timestamps.txt').read_text()
rows=[dict(start=sec(a),end=sec(b),word=w.strip()) for a,b,w in re.findall(r'\[([\d:.]+) --> ([\d:.]+)\](.*)',raw)]
dur=float(subprocess.check_output(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',str(p/'narration.mp3')]))
frames=math.ceil(dur*30)
cues=[]
for ln in (p/'DIRECTION.txt').read_text().splitlines():
 m=re.match(r'(\d+) \| (\d+):(\d+\.\d+) – (\d+):(\d+\.\d+) \| Cue: "(.*)"',ln)
 if m:cues.append(dict(start=int(m[2])*60+float(m[3]),end=int(m[4])*60+float(m[5]),anchor=m[6]))
(p/'timeline.json').write_text(json.dumps(dict(audio_seconds=dur,timestamp_seconds=rows[-1]['end'],frames=frames,fps=30,direction_cues=cues,words=rows),indent=2))
(p/'frames.txt').write_text(str(frames)+'\n')
print(f'Audio {dur:.6f} s / {frames} production frames.')
