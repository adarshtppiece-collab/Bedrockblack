"""Selected motion tests pulled from the same timeline as the master."""
from pathlib import Path
import subprocess as sp,json,os,concurrent.futures,tempfile
d=json.loads(Path("timeline.json").read_text())
fps=int(os.getenv('SAMPLE_FPS','20')); w=int(os.getenv('SAMPLE_WIDTH','1280'))
steps=[(0,0,3.5),(3,.48,3.95),(6,0,2.7),(16,.16,2.6),(30,-.18,2.85),(41,.29,3.6),(50,.31,3.2),(70,.76,4.8),(74,-.18,3.7),(81,0,2.4),(85,.23,2.35),(91,0,2.5),(93,.11,1.78),(97,.07,3.0),(98,0,2.4),(101,.48,2.8),(105,.42,3.25),(112,.25,4.4)]
def run(*args,**kw):sp.run(args,check=True,**kw)
def piece(item):
 i,(k,q,sec)=item
 row=d[k];n=round(fps*(row['start']+q*(row['end']-row['start'])))
 m=min(n+round(sec*fps),round(fps*d[-1]['end']))
 name=f'{tmp}/{i:02d}.mp4'
 print('Review',i+1,'of',len(steps),'cue',k,flush=True)
 with sp.Popen(['./film',str(w),str(fps),str(n),str(m)],stdout=sp.PIPE) as f:
  run('ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','bgra','-s',f'{w}x{w*9//16}','-framerate',str(fps),'-i','-','-c:v','libx264','-threads','1','-crf','19','-preset','veryfast','-pix_fmt','yuv420p',name,stdin=f.stdout)
  if f.wait():raise RuntimeError('frame render failed')
 return (name,n/fps,(m-n)/fps)
with tempfile.TemporaryDirectory() as tmp:
 with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.getenv('WORKERS','2'))) as pool:
  parts=list(pool.map(piece,enumerate(steps)))
 Path(tmp+'/list').write_text(''.join(f"file '{n}'\n" for n,_,_ in parts))
 audio=[]
 if Path('forest.wav').exists():
  filters=''.join(f'[1:a]atrim=start={s}:duration={t},asetpts=PTS-STARTPTS,afade=t=in:d=0.065,afade=t=out:st={t-.08}:d=0.08[a{i}];' for i,(_,s,t) in enumerate(parts))
  filters+=''.join(f'[a{i}]' for i in range(len(parts)))+f'concat=n={len(parts)}:v=0:a=1[m]'
  audio=['-i','forest.wav','-filter_complex',filters,'-map','0:v','-map','[m]','-c:a','aac','-b:a','128k']
 run('ffmpeg','-v','error','-y','-f','concat','-safe','0','-i',tmp+'/list',*audio,'-c:v','copy','-movflags','+faststart','Mammalia_EP002_Part1_V4_Samples.mp4')
