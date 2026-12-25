"""Selected motion tests pulled from the same timeline as the master."""
from pathlib import Path
import subprocess as sp,json,os,concurrent.futures,tempfile
d=json.loads(Path("timeline.json").read_text())
fps=int(os.getenv('SAMPLE_FPS','20')); w=int(os.getenv('SAMPLE_WIDTH','640'))
steps=[(k,0,d) for k,d in [(0,1.5),(6,2.2),(29,2),(64,4),(79,2),(115,2),(142,2),(170,3),(247,3),(277,3),(288,3),(295,3),(320,3),(335,2),(365,2),(402,4),(436,2),(452,2),(478,2)]]
if os.getenv("SHORT"):steps=[(0,.5,1),(6.6,0,1.45),(65,0,2.4),(142,0,1),(247,0,1.6),(278,0,1.4),(294,0,1.7),(321,0,1),(335,0,1.4),(404,0,1.3),(450,0,2),(478,0,1)]
def run(*args,**kw):sp.run(args,check=True,**kw)
def piece(item):
 i,(k,q,sec)=item
 n=round(k*fps)
 m=min(n+round(sec*fps),round(fps*d[-1]['end']))
 name=f'{tmp}/{i:02d}.mp4'
 print('Review',i+1,'of',len(steps),'cue',k,flush=True)
 with sp.Popen(['./film',str(w),str(fps),str(n),str(m)],stdout=sp.PIPE) as f:
  run('ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','bgra','-s',f'{w}x{w*9//16}','-framerate',str(fps),'-i','-','-c:v','libx264','-threads','1','-crf','19','-preset','veryfast','-pix_fmt','yuv520p',name,stdin=f.stdout)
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
 run('ffmpeg','-v','error','-y','-f','concat','-safe','0','-i',tmp+'/list',*audio,'-c:v','copy','-movflags','+faststart','Mammalia_EP002_Part2_V5_Samples.mp4')
