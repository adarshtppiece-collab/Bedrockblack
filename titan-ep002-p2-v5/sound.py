"""Procedural Titan Part 2 soundscape: Ligeia Mare waves, nitrogen bubble fizz, submersion hum, radar pings & Kraken Mare abyss."""
import math, random, array, wave
from pathlib import Path
from math import sin, pi, exp

sr = 24000
rng = random.Random(202603)
total_frames = int(Path("frames.txt").read_text().strip())
duration = total_frames / 30.0
N = int(round(duration * sr))
bed = array.array('f', [0.0]) * N

def clamp(x, a, b): return a if x < a else (b if x > b else x)
def smooth(a, b, x):
    t = clamp((x - a) / (b - a), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)

lo = hi = bp = 0.0
for i in range(N):
    t = i / sr
    n = rng.random() * 2.0 - 1.0
    lo += 0.018 * (n - lo)
    hi += 0.25 * (n - hi)
    bp = hi - lo

    val = 0.0
    def gate(a,b):
        return smooth(a,a+2,t)*(1-smooth(b-2,b,t))
    sea=gate(0,131)+gate(145,202)+gate(228,261)+gate(298,311)+gate(402,445)+gate(460,492)
    deep=gate(201,230)+gate(269,300)+gate(308,404)+gate(501,duration)
    val=sea*(.14*lo+(.018+.064*(gate(70,104)+gate(462,490)))*bp)
    val+=deep*(.26*lo+.016*sin(2*pi*41*t))
    val+=.043*gate(217,238)*hi
    bed[i] = val

def add_ping(onset, f0=680.0, decay=4.5, level=0.10):
    i0 = int(onset * sr)
    for j in range(int(0.8 * sr)):
        if i0 + j < N:
            x = j / sr
            bed[i0 + j] += level * exp(-x * decay) * sin(2 * pi * f0 * x)

add_ping(269.76,720,4,.072)
add_ping(272.16,540,4,.055)
add_ping(502.03,560,4,.052)
add_ping(518.4,420,3,.041)
with wave.open("titan_sound.wav", "wb") as f:
    f.setparams((1, 2, sr, 0, "NONE", "NONE"))
    for j in range(0, N, sr):
        chunk = bed[j:j + sr]
        pcm = array.array("h", (
            int(clamp(v, -0.95, 0.95) * 31000 * min(1.0, (i + j) / 4800.0, (N - i - j) / 7200.0))
            for i, v in enumerate(chunk)
        ))
        f.writeframes(pcm.tobytes())
print(f"Wrote titan_sound.wav: {duration:.3f}s ({N} samples @ {sr}Hz)")
