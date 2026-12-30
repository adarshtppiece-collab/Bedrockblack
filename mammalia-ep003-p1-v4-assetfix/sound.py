"""MAMMALIA EP003 Part 1 V2 — Synchronized Procedural SFX Bed (330.333s, 24kHz mono)."""
import wave
from pathlib import Path
import numpy as np

def synth_p1(sr=24000, frames=9910, out_wav="river_sound_p1.wav"):
    dur = frames / 30.0
    N = int(round(dur * sr))
    t = np.arange(N, dtype=np.float32) / sr
    rng = np.random.default_rng(300302)
    white = rng.uniform(-1.0, 1.0, size=N).astype(np.float32)

    def box_ma(x, k):
        c = np.cumsum(np.insert(x, 0, 0.0))
        out = np.empty_like(x)
        out[:k] = c[1:k+1] / np.arange(1, k+1)
        out[k:] = (c[k+1:] - c[1:-k]) / k
        return out

    lo = box_ma(white, 52)
    mid = box_ma(white, 10) - lo
    hi = white - box_ma(white, 10)

    def sm(a, b, x):
        u = np.clip((x - a) / (b - a + 1e-9), 0.0, 1.0)
        return u * u * (3.0 - 2.0 * u)

    # 1. Continuous ambient bed: dusk Amazon water (0..249.8s) -> Vanderbilt lab hum (249.8..330.3s)
    lab = sm(248.5, 250.2, t)
    uw = np.clip(
        sm(4.2, 4.8, t) * (1.0 - sm(15.4, 16.0, t))
        + sm(55.6, 56.2, t) * (1.0 - sm(63.0, 63.5, t))
        + sm(71.4, 72.0, t) * (1.0 - sm(85.4, 86.0, t))
        + sm(96.5, 97.2, t) * (1.0 - sm(249.0, 250.0, t)),
        0.0, 1.0
    )
    surface_bed = (1.0 - uw) * (1.0 - lab) * (0.065 * lo + 0.032 * mid + 0.012 * hi)
    under_bed = uw * (0.14 * lo + 0.022 * mid + 0.024 * np.sin(2.0 * np.pi * 42.0 * t))
    lab_bed = lab * (0.045 * lo + 0.018 * np.sin(2.0 * np.pi * 60.0 * t) + 0.008 * np.sin(2.0 * np.pi * 120.0 * t))
    bed = surface_bed + under_bed + lab_bed

    def splash(onset, dur_s=0.55, lvl=0.18):
        i0 = int(onset * sr); ln = min(int(dur_s * sr), N - i0)
        if ln > 0:
            x = np.arange(ln, dtype=np.float32) / sr
            env = np.exp(-x * (5.5 / dur_s)) * (1.0 - np.exp(-x * 80.0))
            bed[i0:i0+ln] += lvl * env * (0.55 * mid[i0:i0+ln] + 0.45 * hi[i0:i0+ln])

    def thump(onset, f0=58.0, decay=7.0, lvl=0.26):
        i0 = int(onset * sr); ln = min(int(0.6 * sr), N - i0)
        if ln > 0:
            x = np.arange(ln, dtype=np.float32) / sr
            bed[i0:i0+ln] += lvl * np.exp(-x * decay) * np.sin(2.0 * np.pi * f0 * x)

    def zap(onset, dur_s=0.12, freq=220.0, lvl=0.22):
        i0 = int(onset * sr); ln = min(int(dur_s * sr), N - i0)
        if ln > 0:
            x = np.arange(ln, dtype=np.float32) / sr
            env = np.exp(-x * (18.0 / max(dur_s, 0.05)))
            bed[i0:i0+ln] += lvl * env * (0.65 * np.sin(2.0 * np.pi * freq * x) + 0.35 * hi[i0:i0+ln])

    def bubbles(onset, dur_s=1.8, lvl=0.16):
        for k in range(18):
            o = onset + k * (dur_s / 18.0) * (0.7 + 0.6 * rng.random())
            f0 = 320.0 + 520.0 * rng.random()
            i0 = int(o * sr); ln = min(int(0.09 * sr), N - i0)
            if ln > 0:
                x = np.arange(ln, dtype=np.float32) / sr
                bed[i0:i0+ln] += lvl * np.exp(-x * 38.0) * np.sin(2.0 * np.pi * (f0 + 900.0 * x) * x)

    # Key Foley & Action Cues (locked to master_direction.txt)
    for k in range(5):
        splash(0.70 + k * 0.28, 0.45, 0.14)
        splash(2.55 + k * 0.28, 0.42, 0.13)
    # 0.35s tension drop before S03 suction strike at 9.48s
    bed *= (1.0 - 0.65 * sm(9.05, 9.20, t) * (1.0 - sm(9.45, 9.55, t)))
    thump(9.48, 54.0, 6.5, 0.28); bubbles(9.48, 1.0, 0.14)
    # S07 electric shimmer (37.5..41.0s)
    bed += sm(37.2, 38.5, t) * (1.0 - sm(40.8, 41.3, t)) * 0.055 * np.sin(2.0 * np.pi * 110.0 * t)
    # S10 surface breach & air gulp (64.2s & 67.1s)
    splash(64.2, 0.65, 0.16); thump(67.2, 95.0, 9.0, 0.16)
    # S18-S19 low-voltage sensing pulses (127..145s)
    for k in range(18): zap(127.5 + k * 0.95, 0.06, 140.0, 0.07)
    # S23 hydrodynamic tail-beat thump (183.61s)
    thump(183.61, 48.0, 8.0, 0.24)
    # S24 high-voltage doublet (191.05s & 191.42s)
    zap(191.05, 0.14, 280.0, 0.28); zap(191.42, 0.14, 310.0, 0.30)
    # S26 high-frequency volley (207.4..213.5s)
    for k in range(28): zap(207.4 + k * 0.20, 0.07, 260.0 + (k % 3) * 30.0, 0.12)
    # S30 0.2s capture thump (236.8s)
    thump(236.8, 52.0, 7.0, 0.28); bubbles(236.9, 1.2, 0.15)
    # S35-S37 lab pulses & aborted strike
    zap(279.8, 0.10, 240.0, 0.16); zap(280.1, 0.10, 260.0, 0.16)
    zap(285.2, 0.10, 240.0, 0.18); zap(285.6, 0.10, 260.0, 0.18)
    for k in range(16): zap(294.2 + k * 0.20, 0.07, 250.0, 0.12)
    # S38 normal suction bubble reference (303.8s)
    bubbles(303.8, 2.2, 0.16)
    # S40 gel-punch thud (327.04s) + dramatic gill-slit bubble burst (328.2s)
    bed *= (1.0 - 0.70 * sm(326.6, 326.75, t) * (1.0 - sm(327.0, 327.08, t)))
    thump(327.04, 46.0, 6.0, 0.34)
    bubbles(328.15, 2.1, 0.22)

    # Smooth fade-in and fade-out
    fade_in = np.minimum(1.0, np.arange(N, dtype=np.float32) / 4800.0)
    fade_out = np.minimum(1.0, np.arange(N - 1, -1, -1, dtype=np.float32) / 9600.0)
    pcm = (np.clip(bed * fade_in, -0.95, 0.95) * 30000.0).astype(np.int16)
    with wave.open(out_wav, "wb") as f:
        f.setparams((1, 2, sr, 0, "NONE", "NONE"))
        f.writeframes(pcm.tobytes())
    return dur

if __name__ == "__main__":
    fr = int(Path("frames.txt").read_text().strip())
    d = synth_p1(frames=fr, out_wav="river_sound_p1.wav")
    print(f"Wrote river_sound_p1.wav: {d:.3f}s")
