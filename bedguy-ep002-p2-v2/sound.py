"""BEDGUY EP002 Part 2 V1 — Synchronized Procedural SFX (no narration, no music, 470.333s)."""
import wave
from pathlib import Path
import numpy as np

def synth_p2(sr=24000, frames=14110, out_wav="river_sound_p2.wav"):
    dur = frames / 30.0
    N = int(round(dur * sr))
    t = np.arange(N, dtype=np.float32) / sr
    rng = np.random.default_rng(198602)
    white = rng.uniform(-1.0, 1.0, size=N).astype(np.float32)
    def box_ma(x, k):
        c = np.cumsum(np.insert(x, 0, 0.0))
        out = np.empty_like(x)
        out[:k] = c[1:k+1] / np.arange(1, k+1)
        out[k:] = (c[k+1:] - c[1:-k]) / k
        return out
    lo = box_ma(white, 48); mid = box_ma(white, 8) - lo; hi = white - box_ma(white, 8)
    def sm(a, b, x):
        u = np.clip((x - a) / (b - a), 0.0, 1.0)
        return u * u * (3.0 - 2.0 * u)
    # Match Part 1 V4 closing gate ambience seamlessly at t=0.0!
    bed = 0.075 * lo + 0.032 * mid
    gate_env = np.clip((1.0 - sm(2.5, 4.0, t)) + sm(24.5, 25.5, t)*(1.0 - sm(37.0, 38.0, t)) + sm(47.5, 48.5, t)*(1.0 - sm(54.0, 55.0, t))
                       + sm(58.0, 59.0, t)*(1.0 - sm(64.2, 65.0, t)) + sm(78.0, 79.5, t)*(1.0 - sm(98.5, 99.5, t))
                       + sm(443.2, 444.0, t)*(1.0 - sm(446.3, 447.0, t)), 0.0, 1.0)
    bed += gate_env * (0.22 * lo + 0.12 * mid + 0.035 * hi + 0.035 * np.sin(2.0 * np.pi * 42.0 * t))
    # Underwater low-pass hum for scour, grout, sediment sorting, ship draft, salt wedge, delta platform
    uw = np.clip(sm(3.1, 4.0, t)*(1.0 - sm(24.5, 25.3, t)) + sm(37.2, 38.2, t)*(1.0 - sm(47.5, 48.2, t))
                 + sm(54.2, 55.0, t)*(1.0 - sm(58.0, 58.6, t)) + sm(64.2, 65.0, t)*(1.0 - sm(67.3, 68.0, t))
                 + sm(99.0, 100.0, t)*(1.0 - sm(102.0, 102.6, t)) + sm(105.4, 106.4, t)*(1.0 - sm(130.6, 131.5, t))
                 + sm(225.8, 226.5, t)*(1.0 - sm(237.6, 238.4, t)) + sm(253.0, 254.0, t)*(1.0 - sm(295.4, 296.0, t))
                 + sm(338.8, 339.6, t)*(1.0 - sm(346.8, 347.6, t)) + sm(446.3, 447.0, t)*(1.0 - sm(455.8, 456.6, t))
                 + sm(462.4, 463.0, t)*(1.0 - sm(466.0, 466.8, t)), 0.0, 1.0)
    bed = bed * (1.0 - 0.58 * uw) + uw * (0.17 * lo + 0.042 * np.sin(2.0 * np.pi * 38.0 * t))
    # Hydroelectric turbine mechanical hum (88.7..95.8s)
    hy = sm(88.7, 90.0, t) * (1.0 - sm(95.0, 96.0, t))
    bed += hy * (0.06 * np.sin(2.0 * np.pi * 60.0 * t) + 0.03 * np.sin(2.0 * np.pi * 120.0 * t))
    # Barge/port diesel rumble & grain conveyor (212.7..226.1s) + dredger pump (238..243.4s, 278.3..285.9s)
    ind = sm(212.7, 214.0, t)*(1.0 - sm(225.5, 226.5, t)) + sm(238.0, 239.0, t)*(1.0 - sm(243.0, 243.8, t)) + sm(278.3, 279.0, t)*(1.0 - sm(285.0, 286.0, t))
    bed += np.clip(ind, 0.0, 1.0) * (0.08 * lo + 0.035 * np.sin(2.0 * np.pi * 55.0 * t))
    # Wax Lake wind/reeds/coastal surf + storm peak (375.8..382.1s)
    storm = sm(375.8, 378.5, t)*(1.0 - sm(379.5, 382.2, t))
    coast = sm(317.4, 320.0, t)*(1.0 - sm(443.0, 444.0, t)) + sm(466.5, 467.5, t)
    bed += np.clip(coast, 0.0, 1.0) * (0.05 * mid + 0.03 * hi) + storm * (0.14 * mid + 0.11 * hi)
    # 1973 wing wall fracture thud (31.8s) & rock contact impacts (48..51s, 447..455s)
    def thump(onset, f0, decay, lvl):
        i0 = int(onset * sr); ln = min(int(0.8 * sr), N - i0)
        if ln > 0:
            x = np.arange(ln, dtype=np.float32) / sr
            bed[i0:i0+ln] += lvl * np.exp(-x * decay) * np.sin(2.0 * np.pi * f0 * x)
    thump(31.85, 48.0, 4.0, 0.28)
    for k in range(8): thump(48.0 + k * 0.42, 72.0 + k * 5.0, 8.5, 0.08)
    for k in range(8): thump(447.2 + k * 0.95, 68.0 + k * 4.0, 9.0, 0.06)
    # Seamless edge fade-out at end ONLY (no fade-in at t=0 so P1->P2 join is continuous!)
    fade_out = np.minimum(1.0, np.arange(N - 1, -1, -1, dtype=np.float32) / 9600.0)
    pcm = (np.clip(bed * fade_out, -0.95, 0.95) * 31000.0).astype(np.int16)
    with wave.open(out_wav, "wb") as f:
        f.setparams((1, 2, sr, 0, "NONE", "NONE"))
        f.writeframes(pcm.tobytes())
    return dur

if __name__ == "__main__":
    fr = int(Path("frames.txt").read_text().strip())
    d = synth_p2(frames=fr, out_wav="river_sound_p2.wav")
    print(f"Wrote river_sound_p2.wav: {d:.3f}s")
