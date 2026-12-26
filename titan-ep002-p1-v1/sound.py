"""Procedural Titan atmospheric, wind, methane rain, touchdown & canyon soundscape."""
import math, random, array, wave
from pathlib import Path
from math import sin, pi, exp

sr = 24000
rng = random.Random(202602)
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
    # 0-28s: Deep orbital space drone
    if t < 35.0:
        w = 1.0 - smooth(27.0, 35.0, t)
        val += w * (0.09 * sin(2 * pi * 46.0 * t) + 0.045 * sin(2 * pi * 69.2 * t + 0.4) + 0.03 * lo)

    # 28-67s: Atmospheric entry plasma roar peaking ~43s, softening for tholin close-up
    if 26.0 < t < 70.0:
        env = smooth(26.0, 33.0, t) * (1.0 - smooth(56.0, 68.0, t))
        peak = 1.0 + 0.9 * exp(-((t - 43.0) / 5.5) ** 2)
        val += env * peak * (0.16 * lo + 0.06 * bp)
        # Crystalline shimmer for tholin photochemistry (47-66s)
        sh = smooth(47.0, 52.0, t) * (1.0 - smooth(63.0, 67.0, t))
        val += sh * 0.025 * sin(2 * pi * (520.0 + 40.0 * sin(0.7 * t)) * t)

    # 67-118s: 400 km/h gale (72-108s), then eerie dead silence (113-118s)
    if 67.0 < t < 118.0:
        gale = smooth(70.0, 74.0, t) * (1.0 - smooth(108.0, 113.5, t))
        whistle = sin(2 * pi * (210.0 + 55.0 * sin(0.85 * t)) * t)
        val += gale * (0.24 * lo + 0.14 * bp + 0.028 * whistle)

    # 118-168s: Quiet dense air during slow-mo methane rain
    if 115.0 < t < 172.0:
        env = smooth(115.0, 120.0, t) * (1.0 - smooth(167.0, 172.0, t))
        val += env * (0.045 * lo + 0.012 * sin(2 * pi * 58.0 * t))

    # 168-247s: Descent to Adiri plain + gentle 1 m/s breeze
    if 167.0 < t < 252.0:
        env = smooth(167.0, 174.0, t) * (1.0 - smooth(247.0, 252.0, t))
        breeze = 0.7 + 0.3 * sin(0.45 * t)
        val += env * breeze * (0.075 * lo + 0.018 * bp)

    # 247-368.5s: Northern climb, canyon wind echo, liquid methane river hum -> Ligeia Mare
    if t >= 247.0:
        env = smooth(247.0, 253.0, t)
        canyon = smooth(282.0, 290.0, t) * (1.0 - smooth(350.0, 360.0, t))
        sea = smooth(346.0, 358.0, t)
        val += env * (0.09 * lo + 0.03 * bp * (0.5 + 0.5 * canyon))
        val += (0.04 * canyon + 0.06 * sea) * sin(2 * pi * 52.0 * t + 0.3 * sin(0.4 * t))

    bed[i] = val

def add_hit(onset, tau, level, f0=95.0, f1=45.0):
    i0 = max(0, int(round(onset * sr)))
    i1 = min(N, int(round((onset + tau * 6.0) * sr)))
    b = 0.0
    for i in range(i0, i1):
        x = (i - i0) / sr
        n = rng.uniform(-1.0, 1.0)
        b += 0.14 * (n - b)
        freq = f0 + (f1 - f0) * min(1.0, x / max(tau, 0.05))
        y = 0.55 * sin(2 * pi * freq * x) + 0.45 * b
        bed[i] += y * level * exp(-x / tau) * min(1.0, x * 240.0)

# Parachute canopy pop at 01:09.68
add_hit(69.68, 0.18, 0.34, 130.0, 52.0)
# Slow-motion methane droplets (120-165s)
for k in range(28):
    td = 119.5 + k * 1.55 + rng.uniform(-0.25, 0.25)
    add_hit(td, 0.045, rng.uniform(0.035, 0.075), rng.uniform(420, 640), rng.uniform(240, 360))
# Lens tap at 02:40.48
add_hit(160.48, 0.09, 0.19, 280.0, 110.0)
# Huygens soft touchdown thud at 03:08.81
add_hit(188.81, 0.24, 0.38, 72.0, 32.0)
# Methane evaporation hiss (212-216s)
for i in range(int(211.5 * sr), min(N, int(216.5 * sr))):
    x = i / sr - 211.5
    bed[i] += 0.065 * (rng.random() * 2 - 1) * smooth(0.0, 0.8, x) * (1.0 - smooth(3.2, 5.0, x))
# Fading Cassini telemetry ping (238-242s)
for p_t in (238.5, 239.8, 241.1):
    i0 = int(p_t * sr)
    for j in range(int(0.28 * sr)):
        if i0 + j < N:
            x = j / sr
            bed[i0 + j] += 0.06 * exp(-x * 9.0) * sin(2 * pi * 1420.0 * x)
# 2013 Cassini radar sweep pulse (262-269s)
for r_t in (262.0, 264.2, 266.4):
    i0 = int(r_t * sr)
    for j in range(int(0.65 * sr)):
        if i0 + j < N:
            x = j / sr
            bed[i0 + j] += 0.08 * exp(-x * 3.8) * sin(2 * pi * (320.0 - 110.0 * x) * x)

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
