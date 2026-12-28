"""WHITE HOLE EP002 Titan Part 1 V10 — Procedural Documentary Soundscape (exact 553.267s / 16598 frames)."""
import math, random, array, wave
from pathlib import Path
from math import sin, pi, exp

sr = 24000
rng = random.Random(202608)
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
    lo += 0.016 * (n - lo); hi += 0.24 * (n - hi); bp = hi - lo
    val = 0.0
    if t < 56.0: val += (1.0 - smooth(50.0, 56.0, t)) * (0.045 * sin(2*pi*44.0*t) + 0.025 * sin(2*pi*66.0*t) + 0.02 * lo)
    if 50.0 < t < 78.0: val += smooth(52.0, 60.0, t) * (1.0 - smooth(72.0, 78.0, t)) * (0.22 * lo + 0.08 * bp + 0.06 * sin(2*pi*34.0*t))
    if 74.0 < t < 272.0:
        env = smooth(74.0, 78.0, t) * (1.0 - smooth(268.0, 272.0, t))
        gale = smooth(138.0, 142.0, t) * (1.0 - smooth(149.0, 154.0, t))
        rain = smooth(191.0, 195.0, t) * (1.0 - smooth(219.0, 222.0, t))
        val += env * ((0.06 + 0.14*gale)*lo + (0.03 + 0.08*gale + 0.05*rain)*bp + 0.035*rain*hi)
    if 268.0 < t < 346.0: val += smooth(268.0, 272.0, t) * (1.0 - smooth(341.0, 346.0, t)) * (0.07*lo + 0.025*bp + 0.04*sin(2*pi*48.0*t))
    if (341.0 <= t < 370.0) or (416.0 <= t < 448.0): val += 0.04*sin(2*pi*42.0*t) + 0.02*sin(2*pi*63.0*t)
    if 368.0 < t < 418.0: val += smooth(368.0, 372.0, t) * (1.0 - smooth(414.0, 418.0, t)) * (0.09*lo + 0.05*bp)
    if t >= 444.0: val += smooth(444.0, 449.0, t) * (0.08*lo + 0.04*bp + 0.045*sin(2*pi*52.0*t))
    bed[i] = val

def add_pulse(onset, f0, decay, level, dur=0.6):
    i0 = int(onset * sr)
    for j in range(int(dur * sr)):
        if i0 + j < N:
            x = j / sr
            bed[i0 + j] += level * exp(-x * decay) * sin(2 * pi * f0 * x)

add_pulse(270.75, 58.0, 5.5, 0.24, 0.6)
add_pulse(421.0, 720.0, 4.2, 0.09, 0.7)
add_pulse(428.5, 640.0, 4.5, 0.08, 0.7)

with wave.open("titan_sound.wav", "wb") as f:
    f.setparams((1, 2, sr, 0, "NONE", "NONE"))
    for j in range(0, N, sr):
        chunk = bed[j:j + sr]
        pcm = array.array("h", (int(clamp(v, -0.95, 0.95) * 31000 * min(1.0, (i+j)/4800.0, (N-i-j)/7200.0)) for i, v in enumerate(chunk)))
        f.writeframes(pcm.tobytes())
print(f"Wrote titan_sound.wav: {duration:.3f}s ({N} samples @ {sr}Hz)")
