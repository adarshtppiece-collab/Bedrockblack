import sys, os, subprocess as sp, json, math, re

def duration():
    a, b, c = map(float, re.findall(r'--> ([\d:.]+)', open('timestamps.txt').read())[-1].split(':'))
    return math.ceil((3600 * a + 60 * b + c) * 30)

N = duration()

def frames(mode, start=0):
    if mode == 'review':
        # 10 key V4 verification beats across Part 2 (starting at frame 0!)
        return [s * 30 + j for s in [0, 16, 52, 132, 181, 274, 326, 365, 441, 524] for j in range(90)]
    if mode == 'test':
        return list(range(start * 30, min(N, start * 30 + 450)))
    return list(range(N))

def validate(path, n, w, fps):
    d = json.loads(sp.check_output([
        'ffprobe', '-v', 'error', '-select_streams', 'v:0',
        '-show_streams', '-of', 'json', path
    ]))['streams'][0]
    assert (int(d['nb_frames']), d['width'], d['height'], d['r_frame_rate'], d['codec_name'], d['pix_fmt']) == (
        n, w, w * 9 // 16, str(fps) + '/1', 'h264', 'yuv420p'
    ), d
    assert abs(float(d['duration']) - n / fps) < 0.05

def render(path, F, w, fps):
    from director import frame
    p = sp.Popen(
        f'ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s {w}x{w*9//16} -r {fps} -i - '
        f'-c:v libx264 -threads 2 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart {path}'.split(),
        stdin=sp.PIPE
    )
    for j, i in enumerate(F):
        if j % 60 == 0:
            print(j, len(F), i, flush=True)
        p.stdin.write(frame(i / 30.0, w).tobytes())
    p.stdin.close()
    assert p.wait() == 0
    validate(path, len(F), w, fps)

if __name__ == '__main__':
    action, mode, start, width, count, job = sys.argv[1:]
    F = frames(mode, int(start))
    w = int(width)
    n = int(count)
    assert F and w in (1280, 1920, 2560)

    def section(i):
        return F[len(F) * i // n : len(F) * (i + 1) // n]

    if action == 'render':
        render('seg' + job + '.mp4', section(int(job)), w, 30)
    else:
        with open('parts', 'w') as f:
            for i in range(n):
                name = f'seg{i}.mp4'
                validate(name, len(section(i)), w, 30)
                print('file ' + name, file=f)
        cmd = 'ffmpeg -y -loglevel error -f concat -safe 0 -i parts'.split()
        if job == 'ambience':
            import numpy as np, wave
            with wave.open('wind.wav', 'wb') as a:
                a.setparams((1, 2, 48000, 0, 'NONE', ''))
                rng = np.random.default_rng(42)
                noise = rng.normal(size=len(F) * 40 + 1)
                for j, i in enumerate(F):
                    x = np.arange(1600) / 48000 + i / 30.0
                    y = np.interp(np.arange(1600) / 40, np.arange(41), noise[j * 40 : j * 40 + 41]) * (105 + 45 * np.sin(x * .77))
                    if 242 * 30 < i < 288 * 30 or 354 * 30 < i < 378 * 30:
                        y += 120 * np.sin(2 * np.pi * 60 * x)
                    a.writeframes(y.astype('<i2').tobytes())
            cmd += '-i wind.wav -c:a aac -b:a 192k'.split()
        if job == 'voice':
            assert mode == 'full'
            cmd += '-i narration.mp3 -af apad -shortest -c:a aac -b:a 192k'.split()
        out_mp4 = 'Bedrock_P2_V4.mp4'
        sp.check_call(cmd + ['-c:v', 'copy', '-movflags', '+faststart', out_mp4])
        validate(out_mp4, len(F), w, 30)
