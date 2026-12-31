"""MAMMALIA EP003 Part 2 V2 — Synchronized Procedural SFX Bed (428.133s, 24kHz mono, SFX ONLY).
Continuous ambient lab hum handoff from Part 1 (no fade-in, no silence gap).
"""
import wave
from pathlib import Path
import numpy as np

def synth_p2(sr=24000, frames=12844, out_wav="river_sound_p2.wav"):
    dur = frames / 30.0
    N = int(round(dur * sr))
    t = np.arange(N, dtype=np.float32) / sr
    # Global time continues seamlessly from Part 1 end (9910 / 30.0 = 330.333333s)
    t_glob = (9910.0 / 30.0) + t
    rng = np.random.default_rng(300303)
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

    # Ambient beds:
    # 0..65.0s: Vanderbilt lab hum (exact match to P1 end!)
    # 65.0..89.7s: Underwater river bed
    # 89.7..122.9s: Lab tank
    # 122.9..207.6s: Deep diagnostic underwater pulse hum
    # 207.6..303.9s: Lab tank
    # 303.9..317.1s: Dry-season shallow pool surface
    # 317.1..428.1s: Flooded Amazon lake (twilight -> night -> dawn)
    lab = (
        (1.0 - sm(64.5, 65.5, t))
        + sm(89.2, 90.2, t) * (1.0 - sm(122.4, 123.4, t))
        + sm(207.1, 208.1, t) * (1.0 - sm(303.4, 304.4, t))
    )
    lab = np.clip(lab, 0.0, 1.0)
    uw = np.clip(
        sm(64.8, 65.5, t) * (1.0 - sm(89.2, 90.0, t))
        + sm(122.5, 123.5, t) * (1.0 - sm(207.0, 208.0, t))
        + sm(316.8, 317.6, t) * (1.0 - sm(336.6, 337.4, t))
        + sm(369.5, 370.2, t) * (1.0 - sm(382.5, 383.2, t))
        + sm(410.2, 411.0, t) * (1.0 - sm(424.8, 425.6, t)),
        0.0, 1.0
    )
    surf = np.clip(1.0 - lab - uw, 0.0, 1.0)

    lab_bed = lab * (0.045 * lo + 0.018 * np.sin(2.0 * np.pi * 60.0 * t_glob) + 0.008 * np.sin(2.0 * np.pi * 120.0 * t_glob))
    under_bed = uw * (0.14 * lo + 0.022 * mid + 0.024 * np.sin(2.0 * np.pi * 42.0 * t_glob))
    surface_bed = surf * (0.065 * lo + 0.032 * mid + 0.012 * hi)
    bed = lab_bed + under_bed + surface_bed

    def splash(onset, dur_s=0.55, lvl=0.18):
        i0 = int(onset * sr); ln = min(int(dur_s * sr), N - i0)
        if i0 >= 0 and ln > 0:
            x = np.arange(ln, dtype=np.float32) / sr
            env = np.exp(-x * (5.5 / dur_s)) * (1.0 - np.exp(-x * 80.0))
            bed[i0:i0+ln] += lvl * env * (0.55 * mid[i0:i0+ln] + 0.45 * hi[i0:i0+ln])

    def thump(onset, f0=58.0, decay=7.0, lvl=0.26):
        i0 = int(onset * sr); ln = min(int(0.6 * sr), N - i0)
        if i0 >= 0 and ln > 0:
            x = np.arange(ln, dtype=np.float32) / sr
            bed[i0:i0+ln] += lvl * np.exp(-x * decay) * np.sin(2.0 * np.pi * f0 * x)

    def zap(onset, dur_s=0.10, freq=240.0, lvl=0.18):
        i0 = int(onset * sr); ln = min(int(dur_s * sr), N - i0)
        if i0 >= 0 and ln > 0:
            x = np.arange(ln, dtype=np.float32) / sr
            env = np.exp(-x * (18.0 / max(dur_s, 0.05)))
            bed[i0:i0+ln] += lvl * env * (0.65 * np.sin(2.0 * np.pi * freq * x) + 0.35 * hi[i0:i0+ln])

    def bubbles(onset, dur_s=1.6, lvl=0.16):
        for k in range(16):
            o = onset + k * (dur_s / 16.0) * (0.7 + 0.6 * rng.random())
            f0 = 320.0 + 520.0 * rng.random()
            i0 = int(o * sr); ln = min(int(0.09 * sr), N - i0)
            if i0 >= 0 and ln > 0:
                x = np.arange(ln, dtype=np.float32) / sr
                bed[i0:i0+ln] += lvl * np.exp(-x * 38.0) * np.sin(2.0 * np.pi * (f0 + 900.0 * x) * x)

    # Synchronized Foley & Action Cues
    # S41 continuation tail of P1 gill bubbles
    bubbles(0.02, 0.65, 0.10)
    # S43 seven-rod twitch & strike
    thump(34.3, 62.0, 9.0, 0.18); zap(36.2, 0.09, 250.0, 0.14); thump(40.2, 52.0, 7.0, 0.24)
    # S44 rotating carbon disc high-voltage pulse train (55..64.5s)
    for k in range(42): zap(55.2 + k * 0.22, 0.06, 280.0 + (k % 3) * 25.0, 0.11)
    # S45 high-voltage tracking & suction capture at 88.2s
    for k in range(36): zap(70.0 + k * 0.45, 0.07, 260.0, 0.10)
    thump(88.2, 50.0, 6.5, 0.28); bubbles(88.3, 1.1, 0.16)
    # S46 crayfish escape snap at 97.6s
    for k in range(12): zap(95.4 + k * 0.25, 0.06, 270.0, 0.12)
    thump(97.6, 82.0, 11.0, 0.26); splash(97.7, 0.35, 0.14)
    # S49-S50 electrocyte ion pulse & 860V series discharge
    zap(157.5, 0.15, 190.0, 0.14); zap(173.8, 0.22, 310.0, 0.24); zap(180.0, 0.25, 340.0, 0.26)
    # S52 curled dipole doubling bursts
    for k in range(20): zap(216.0 + k * 0.35, 0.07, 290.0, 0.14)
    # S53 crayfish fatigue bursts & lengthwise swallow at 247.5s
    for k in range(24): zap(228.5 + k * 0.42, 0.07, 260.0, 0.12)
    thump(247.5, 54.0, 7.0, 0.26); bubbles(247.6, 1.2, 0.16)
    # S55 defensive leap on lab net (270..274s)
    splash(269.8, 0.65, 0.20)
    for k in range(16): zap(270.4 + k * 0.22, 0.08, 320.0, 0.18)
    # S57 crocodile head LED leap (294.5..303s)
    splash(294.2, 0.60, 0.18)
    for k in range(22): zap(295.4 + k * 0.32, 0.08, 330.0, 0.16)
    # S58 dry-season pool leap (311.5..316.5s)
    splash(311.6, 0.70, 0.22)
    for k in range(14): zap(312.0 + k * 0.28, 0.08, 300.0, 0.15)
    # S61 coordinated curl & silver fish scatter into air (367.4..369.5s)
    bed += sm(366.8, 367.4, t) * (1.0 - sm(368.5, 369.4, t)) * 0.06 * np.sin(2.0 * np.pi * 115.0 * t)
    for k in range(10): splash(367.5 + k * 0.18, 0.42, 0.16)
    # S62 surface capture at 375.5s
    thump(375.5, 52.0, 6.5, 0.26); bubbles(375.6, 1.0, 0.15)
    # S64 night air breath (422.8s) & dawn surface rises (425.6..427.4s)
    splash(422.8, 0.55, 0.14); thump(423.0, 90.0, 9.0, 0.14)
    splash(425.8, 0.50, 0.12); splash(426.6, 0.48, 0.10)

    # NO fade-in at Part 1 -> Part 2 boundary! Gentle natural fade-out only at very end of documentary.
    fade_out = np.minimum(1.0, np.arange(N - 1, -1, -1, dtype=np.float32) / 14400.0)
    pcm = (np.clip(bed * fade_out, -0.95, 0.95) * 30000.0).astype(np.int16)
    with wave.open(out_wav, "wb") as f:
        f.setparams((1, 2, sr, 0, "NONE", "NONE"))
        f.writeframes(pcm.tobytes())
    return dur

if __name__ == "__main__":
    fr = int(Path("frames.txt").read_text().strip())
    d = synth_p2(frames=fr, out_wav="river_sound_p2.wav")
    print(f"Wrote river_sound_p2.wav: {d:.3f}s")
