"""Selected motion tests pulled from the same timeline as the master."""
from pathlib import Path
import subprocess as sp, json, os, concurrent.futures, tempfile

d = json.loads(Path("timeline.json").read_text())
total_frames_30 = int(Path("frames.txt").read_text().strip())
fps = int(os.getenv('SAMPLE_FPS', '20'))
w = int(os.getenv('SAMPLE_WIDTH', '640'))
steps = [
    (0, 2.5), (30, 2.5), (56, 2.5), (72, 2.5), (120, 3.0),
    (175, 2.5), (195, 2.5), (260, 2.5), (290, 2.5), (312, 3.0), (355, 3.5)
]

def run(*args, **kw):
    sp.run(args, check=True, **kw)

def piece(item):
    i, (k, sec) = item
    n = round(k * fps)
    m = min(n + round(sec * fps), round(fps * (total_frames_30 / 30.0)))
    name = f'{tmp}/{i:02d}.mp4'
    print(f'Review {i+1} of {len(steps)} at {k}s', flush=True)
    with sp.Popen(['./film', str(w), str(fps), str(n), str(m)], stdout=sp.PIPE) as f:
        run('ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'bgra',
            '-s', f'{w}x{w*9//16}', '-framerate', str(fps), '-i', '-',
            '-c:v', 'libx264', '-threads', '1', '-crf', '19', '-preset', 'veryfast',
            '-pix_fmt', 'yuv420p', name, stdin=f.stdout)
        if f.wait():
            raise RuntimeError('frame render failed')
    return (name, n / fps, (m - n) / fps)

with tempfile.TemporaryDirectory() as tmp:
    with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.getenv('WORKERS', str(os.cpu_count() or 2)))) as pool:
        parts = list(pool.map(piece, enumerate(steps)))
    Path(tmp + '/list').write_text(''.join(f"file '{n}'\n" for n, _, _ in parts))
    audio = []
    if Path('titan_sound.wav').exists():
        filters = ''.join(f'[1:a]atrim=start={s}:duration={t},asetpts=PTS-STARTPTS,afade=t=in:d=0.065,afade=t=out:st={max(0.01,t-0.08)}:d=0.08[a{i}];' for i, (_, s, t) in enumerate(parts))
        filters += ''.join(f'[a{i}]' for i in range(len(parts))) + f'concat=n={len(parts)}:v=0:a=1[m]'
        audio = ['-i', 'titan_sound.wav', '-filter_complex', filters, '-map', '0:v', '-map', '[m]', '-c:a', 'aac', '-b:a', '128k']
    run('ffmpeg', '-v', 'error', '-y', '-f', 'concat', '-safe', '0', '-i', tmp + '/list', *audio, '-c:v', 'copy', '-movflags', '+faststart', 'WHITE_HOLE_EP002_Part1_V1_Samples.mp4')
