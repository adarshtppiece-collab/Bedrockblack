"""BEDGUY EP002 Part 1 V3 — Vectorized Synchronized Procedural River & Flood Soundscape (582.900s)."""
import wave
from pathlib import Path
import numpy as np

sr = 24000
total_frames = int(Path("frames.txt").read_text().strip())
duration = total_frames / 30.0
N = int(round(duration * sr))
t = np.arange(N, dtype=np.float32) / sr

rng = np.random.default_rng(197303)
white = rng.uniform(-1.0, 1.0, size=N).astype(np.float32)

# Fast vectorized multi-band moving-average filters (low rumble + mid river roar + high spray)
def box_ma(x, k):
    c = np.cumsum(np.insert(x, 0, 0.0))
    out = np.empty_like(x)
    out[:k] = c[1:k+1] / np.arange(1, k+1)
    out[k:] = (c[k+1:] - c[1:-k]) / k
    return out

lo = box_ma(white, 48)
mid = box_ma(white, 8) - lo
hi = white - box_ma(white, 8)

def smooth(a, b, x):
    u = np.clip((x - a) / (b - a), 0.0, 1.0)
    return u * u * (3.0 - 2.0 * u)

bed = 0.075 * lo + 0.032 * mid

# 1973 Low Sill emergency gate roar & scour rumble
gate_env = np.clip((1.0 - smooth(48.0, 54.0, t)) + smooth(493.0, 498.0, t) * (1.0 - smooth(560.0, 563.0, t)) + smooth(576.5, 579.0, t), 0.0, 1.0)
bed += gate_env * (0.22 * lo + 0.12 * mid + 0.035 * hi + 0.035 * np.sin(2.0 * np.pi * 42.0 * t))

# Underwater scour & sediment sorting muffled low-pass hum
uw = np.clip(smooth(3.2, 4.0, t) * (1.0 - smooth(8.4, 9.2, t))
             + smooth(17.0, 18.0, t) * (1.0 - smooth(29.8, 30.8, t))
             + smooth(120.5, 122.0, t) * (1.0 - smooth(132.5, 134.0, t)), 0.0, 1.0)
bed = bed * (1.0 - 0.55 * uw) + uw * (0.18 * lo + 0.045 * np.sin(2.0 * np.pi * 38.0 * t))

# 1972-1973 persistent rainfall
rain = smooth(561.5, 563.5, t) * (1.0 - smooth(576.0, 578.0, t))
bed += rain * (0.08 * mid + 0.045 * hi)

# Wing-wall collapse structural thud (34.85s) & riprap boulder splashes
def add_thump(onset, f0=52.0, decay=5.0, level=0.25):
    i0 = int(onset * sr)
    ln = min(int(0.8 * sr), N - i0)
    if ln > 0:
        x = np.arange(ln, dtype=np.float32) / sr
        bed[i0:i0+ln] += level * np.exp(-x * decay) * np.sin(2.0 * np.pi * f0 * x)

add_thump(34.85, 48.0, 4.2, 0.28)
for k in range(8):
    add_thump(36.2 + k * 0.52, 74.0 + k * 4.0, 8.5, 0.09)

# Clean edge fades
fade_in = np.minimum(1.0, np.arange(N, dtype=np.float32) / 4800.0)
fade_out = np.minimum(1.0, np.arange(N - 1, -1, -1, dtype=np.float32) / 7200.0)
pcm = (np.clip(bed * fade_in * fade_out, -0.95, 0.95) * 31000.0).astype(np.int16)

with wave.open("river_sound.wav", "wb") as f:
    f.setparams((1, 2, sr, 0, "NONE", "NONE"))
    f.writeframes(pcm.tobytes())
print(f"Wrote river_sound.wav: {duration:.3f}s ({N} samples @ {sr}Hz)")
