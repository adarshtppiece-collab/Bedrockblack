"""
ALLBLACK Reusable Cinematic Audio Engine (v1.0.0)
Memory-safe, deterministic 48 kHz stereo mixer supporting both drop-in WAV foley assets
and multi-layered physical/spectral synthesis fallbacks (Option B).
"""
import os
import json
import math
import wave
import numpy as np
from scipy import signal

AUDIO_ENGINE_VERSION = "1.0.1"
SR = 48000

_DIR = os.path.dirname(os.path.abspath(__file__))
_ROOT = os.path.dirname(_DIR)
_AUDIO_ASSETS = os.path.join(_ROOT, "assets", "audio")


def _iir_filter(x, btype, cutoff, order=2, sr=SR):
    nyq = 0.5 * sr
    if isinstance(cutoff, (list, tuple)):
        wn = [max(1e-4, min(0.98, c / nyq)) for c in cutoff]
    else:
        wn = max(1e-4, min(0.98, cutoff / nyq))
    sos = signal.butter(order, wn, btype=btype, output="sos")
    return signal.sosfilt(sos, x, axis=0).astype(np.float32)


def _pink_noise_fast(n, rng):
    """Paul Kellet 3-pole IIR pink noise approximation — O(N), tiny RAM, warm 1/f spectrum."""
    w = rng.normal(0.0, 1.0, size=n).astype(np.float32)
    b = np.array([0.049922035, -0.095993537, 0.050612699, -0.004408786], dtype=np.float64)
    a = np.array([1.0, -2.494956002, 2.017265875, -0.522189400], dtype=np.float64)
    p = signal.lfilter(b, a, w).astype(np.float32)
    std = float(np.std(p))
    return (p / std) if std > 1e-7 else p


def _load_wav_stereo(path, target_sr=SR):
    with wave.open(path, "rb") as w:
        nch = w.getnchannels()
        sw = w.getsampwidth()
        fr = w.getframerate()
        raw = w.readframes(w.getnframes())
    if sw == 2:
        data = np.frombuffer(raw, dtype=np.int16).astype(np.float32) / 32768.0
    elif sw == 4:
        data = np.frombuffer(raw, dtype=np.int32).astype(np.float32) / 2147483648.0
    else:
        raise ValueError(f"Unsupported WAV width {sw}")
    data = data.reshape(-1, nch)
    if nch == 1:
        data = np.repeat(data, 2, axis=1)
    elif nch > 2:
        data = data[:, :2]
    if fr != target_sr:
        n_new = int(round(len(data) * target_sr / float(fr)))
        data = signal.resample(data, n_new, axis=0).astype(np.float32)
    return data


def _synthesize_asset(asset_id, n_samples, seed, pitch_ratio=1.0):
    rng = np.random.default_rng(seed)
    t = (np.arange(n_samples, dtype=np.float32) / float(SR))
    out = np.zeros((n_samples, 2), dtype=np.float32)
    two_pi = np.float32(2.0 * math.pi)

    if asset_id == "drone_deep_space":
        f0 = np.float32(46.25 * pitch_ratio)
        for ch in range(2):
            det = np.float32(1.0022 if ch == 0 else 0.9978)
            mod1 = np.float32(0.55) + np.float32(0.45) * np.sin(two_pi * np.float32(0.043) * t + np.float32(ch * 1.4))
            mod2 = np.float32(0.50) + np.float32(0.50) * np.sin(two_pi * np.float32(0.027) * t + np.float32(ch * 2.3 + 0.8))
            harm = (
                np.float32(0.55) * np.sin(two_pi * (f0 * det) * t) * mod1
                + np.float32(0.30) * np.sin(two_pi * (f0 * np.float32(1.498) * det) * t + np.float32(0.7)) * mod2
                + np.float32(0.14) * np.sin(two_pi * (f0 * np.float32(2.003) * det) * t + np.float32(1.9)) * (np.float32(0.6) + np.float32(0.4) * mod1)
            )
            air = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [32.0, 185.0], order=2)
            out[:, ch] = np.float32(0.62) * harm + np.float32(0.38) * air

    elif asset_id == "room_tone_void":
        for ch in range(2):
            bed = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [36.0, 145.0], order=2)
            swell = np.float32(0.75) + np.float32(0.25) * np.sin(two_pi * np.float32(0.055) * t + np.float32(ch * 1.8))
            out[:, ch] = bed * swell * np.float32(0.55)

    elif asset_id == "sub_swell_scale":
        dur_s = max(1e-5, float(t[-1]))
        env = np.power(np.maximum(np.float32(0.0), np.sin(np.float32(math.pi) * np.clip(t / np.float32(dur_s), 0.0, 1.0))), np.float32(1.35))
        f_sweep = (np.float32(42.0) + np.float32(18.0) * (t / np.float32(dur_s))) * np.float32(pitch_ratio)
        phase = (two_pi * np.cumsum(f_sweep, dtype=np.float64) / SR).astype(np.float32)
        for ch in range(2):
            p = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [38.0, 260.0], order=2)
            tone = np.float32(0.58) * np.sin(phase + np.float32(ch * 0.35)) + np.float32(0.28) * np.sin(phase * np.float32(1.5) + np.float32(ch * 0.7))
            shimmer = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [480.0, 1300.0], order=2) * np.float32(0.14)
            out[:, ch] = (tone + np.float32(0.45) * p + shimmer) * env

    elif asset_id == "ice_granular_shimmer":
        for ch in range(2):
            frost = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [1800.0, 6200.0], order=2) * np.float32(0.34)
            low_grav = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [75.0, 220.0], order=2) * np.float32(0.42)
            ticks = np.zeros(n_samples, dtype=np.float32)
            n_ticks = max(4, int((n_samples / SR) * 8.0))
            pos = rng.integers(0, max(1, n_samples - 2200), size=n_ticks)
            for idx in pos:
                dur_t = int(rng.integers(500, 1800))
                tt = np.arange(dur_t, dtype=np.float32) / float(SR)
                freq = np.float32(rng.uniform(2400.0, 5600.0) * pitch_ratio)
                amp = np.float32(rng.uniform(0.06, 0.20))
                dec = np.float32(rng.uniform(45.0, 110.0))
                ticks[idx:idx+dur_t] += np.sin(two_pi * freq * tt) * np.exp(-tt * dec) * amp
            out[:, ch] = frost + low_grav + ticks

    elif asset_id == "ice_crack_subtle":
        # Realistic brittle crystalline ice tap & micro-fracture (exact peak at ~5 ms)
        trans_env = np.where(t < 0.002, t / np.float32(0.002), np.exp(-(t - np.float32(0.002)) / np.float32(0.016))).astype(np.float32)
        burst_l = _iir_filter(rng.normal(0, 1, n_samples).astype(np.float32), "bandpass", [1400.0, 7200.0], order=2) * trans_env
        burst_r = _iir_filter(rng.normal(0, 1, n_samples).astype(np.float32), "bandpass", [1400.0, 7200.0], order=2) * trans_env
        modes = [(620.0, 0.34, 24.0), (1340.0, 0.42, 34.0), (2280.0, 0.36, 48.0), (3790.0, 0.28, 65.0), (5410.0, 0.16, 95.0)]
        modal = np.zeros(n_samples, dtype=np.float32)
        for mf, ma, dec in modes:
            modal += np.float32(ma) * np.sin(two_pi * np.float32(mf * pitch_ratio) * t + np.float32(rng.uniform(0, 6.28))) * np.exp(-t * np.float32(dec))
        thud = np.float32(0.28) * np.sin(two_pi * np.float32(115.0) * t) * np.exp(-t * np.float32(28.0))
        tail = np.zeros((n_samples, 2), dtype=np.float32)
        for off_s, amp_t, pan_t in [(0.045, 0.22, -0.25), (0.115, 0.14, 0.30), (0.230, 0.08, -0.15)]:
            i0 = int(off_s * SR)
            dl = min(n_samples - i0, 3000)
            if dl > 100:
                tl = np.arange(dl, dtype=np.float32) / float(SR)
                fr = np.float32(rng.uniform(3100.0, 5600.0) * pitch_ratio)
                g = np.sin(two_pi * fr * tl) * np.exp(-tl * np.float32(55.0)) * np.float32(amp_t)
                tail[i0:i0+dl, 0] += g * np.float32(0.5 - 0.5 * pan_t)
                tail[i0:i0+dl, 1] += g * np.float32(0.5 + 0.5 * pan_t)
        out[:, 0] = np.float32(0.48) * burst_l + np.float32(0.42) * modal + thud + tail[:, 0]
        out[:, 1] = np.float32(0.48) * burst_r + np.float32(0.42) * modal + thud + tail[:, 1]

    elif asset_id == "cassini_plasma":
        for ch in range(2):
            band = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [280.0, 920.0], order=2)
            f_sw = (np.float32(420.0) + np.float32(135.0) * np.sin(two_pi * np.float32(0.08) * t + np.float32(ch * 1.1))) * np.float32(pitch_ratio)
            ph = (two_pi * np.cumsum(f_sw, dtype=np.float64) / SR).astype(np.float32)
            ethereal = np.sin(ph) * (np.float32(0.35) + np.float32(0.35) * np.sin(two_pi * np.float32(0.19) * t + np.float32(ch)))
            low_hum = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [52.0, 140.0], order=2)
            out[:, ch] = np.float32(0.42) * band + np.float32(0.22) * ethereal + np.float32(0.36) * low_hum

    elif asset_id == "daphnis_accent":
        dur_s = max(1e-5, float(t[-1]))
        env = ((np.float32(1.0) - np.exp(-t / np.float32(1.15))) * np.exp(-np.maximum(np.float32(0.0), t - np.float32(dur_s * 0.52)) / np.float32(max(1.0, dur_s * 0.32)))).astype(np.float32)
        freqs = [55.0, 82.41, 110.0, 164.81, 246.94]
        amps = [0.42, 0.28, 0.20, 0.14, 0.08]
        for ch in range(2):
            acc = np.zeros(n_samples, dtype=np.float32)
            for k, (f_h, a_h) in enumerate(zip(freqs, amps)):
                det = 1.0 + ((k % 2) * 2 - 1) * (0.0018 if ch == 0 else -0.0021)
                acc += np.float32(a_h) * np.sin(two_pi * np.float32(f_h * pitch_ratio * det) * t + np.float32(k * 0.9 + ch * 0.4))
            air = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [90.0, 620.0], order=2) * np.float32(0.24)
            out[:, ch] = (acc + air) * env

    elif asset_id == "cassini_hiss_pops":
        # April 2017 Cassini RPWS Grand Finale sound: steady soft radio-plasma hiss + a few crisp tiny dust pops!
        for ch in range(2):
            hiss = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [750.0, 4600.0], order=2) * np.float32(0.24)
            bed = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [60.0, 220.0], order=2) * np.float32(0.18)
            out[:, ch] = hiss + bed
        # Place 5 deliberate, crisp micro-dust pops timed precisely during "just a few little pops"
        dur_tot = n_samples / float(SR)
        pop_times = [dur_tot * 0.44, dur_tot * 0.56, dur_tot * 0.65, dur_tot * 0.77, dur_tot * 0.86]
        pop_pans = [-0.30, 0.22, -0.10, 0.35, 0.05]
        for pt, pp in zip(pop_times, pop_pans):
            i0 = int(pt * SR)
            dl = min(n_samples - i0, 960)
            if dl > 40:
                tl = np.arange(dl, dtype=np.float32) / float(SR)
                env_p = np.exp(-tl * np.float32(280.0))
                pop = (np.float32(0.65) * np.sin(two_pi * np.float32(1950.0 * pitch_ratio) * tl)
                       + np.float32(0.45) * rng.normal(0, 1, dl).astype(np.float32)) * env_p * np.float32(1.15)
                out[i0:i0+dl, 0] += pop * np.float32(0.5 - 0.5 * pp)
                out[i0:i0+dl, 1] += pop * np.float32(0.5 + 0.5 * pp)

    elif asset_id == "impact_meteor":
        # Hypervelocity meteoroid impact on ring ice: tight low punch + crisp crystalline ejecta spray (no cartoon explosion!)
        trans = np.where(t < 0.004, t / np.float32(0.004), np.exp(-(t - np.float32(0.004)) / np.float32(0.14))).astype(np.float32)
        punch = np.float32(0.55) * np.sin(two_pi * np.float32(62.0 * pitch_ratio) * t) * np.exp(-t * np.float32(6.5))
        for ch in range(2):
            crisp = _iir_filter(rng.normal(0, 1, n_samples).astype(np.float32), "bandpass", [1100.0, 6800.0], order=2) * trans * np.float32(0.42)
            tail = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [160.0, 900.0], order=2) * np.exp(-t * np.float32(1.4)) * np.float32(0.32)
            out[:, ch] = punch + crisp + tail

    elif asset_id == "magnetic_vapor":
        # Expanding/cooling vapor condensing & sweeping upward along magnetic field lines
        dur_s = max(1e-5, float(t[-1]))
        u = np.clip(t / np.float32(dur_s), 0.0, 1.0)
        f_up = (np.float32(180.0) + np.float32(340.0) * (u * u)) * np.float32(pitch_ratio)
        ph = (two_pi * np.cumsum(f_up, dtype=np.float64) / SR).astype(np.float32)
        for ch in range(2):
            airy = _iir_filter(_pink_noise_fast(n_samples, rng), "bandpass", [600.0, 3200.0], order=2) * np.float32(0.36)
            harm = np.sin(ph + np.float32(ch * 0.45)) * np.float32(0.28)
            out[:, ch] = (airy + harm) * np.sin(np.float32(math.pi) * u)

    rms = float(np.sqrt(np.mean(out * out, dtype=np.float64)))
    if rms > 1e-7:
        out *= np.float32(0.25 / rms)
    return out


def _apply_fade(buf, fade_in_s, fade_out_s, sr=SR):
    n = len(buf)
    if fade_in_s > 0.0:
        ni = min(n, int(round(fade_in_s * sr)))
        if ni > 1:
            w = (0.5 * (1.0 - np.cos(np.pi * np.linspace(0.0, 1.0, ni)))).astype(np.float32)
            buf[:ni] *= w[:, None]
    if fade_out_s > 0.0:
        no = min(n, int(round(fade_out_s * sr)))
        if no > 1:
            w = (0.5 * (1.0 + np.cos(np.pi * np.linspace(0.0, 1.0, no)))).astype(np.float32)
            buf[-no:] *= w[:, None]
    return buf


def _apply_pan(buf, pan_start, pan_end):
    n = len(buf)
    pan = np.clip(np.linspace(float(pan_start), float(pan_end), n, dtype=np.float32), -1.0, 1.0)
    ang = (pan + np.float32(1.0)) * np.float32(0.25 * math.pi)
    buf[:, 0] *= np.cos(ang) * np.float32(math.sqrt(2.0))
    buf[:, 1] *= np.sin(ang) * np.float32(math.sqrt(2.0))
    return buf


def _soft_limiter(stereo, ceiling_db=-1.5):
    ceil = np.float32(10.0 ** (ceiling_db / 20.0))
    peak = float(np.max(np.abs(stereo)))
    if peak <= float(ceil):
        return stereo
    thresh = np.float32(0.72) * ceil
    headroom = ceil - thresh
    mag = np.abs(stereo)
    over = np.maximum(np.float32(0.0), mag - thresh)
    comp = thresh + headroom * np.tanh(over / np.float32(max(1e-6, float(headroom))))
    return np.where(mag > thresh, np.sign(stereo) * comp, stereo)


def render_soundscape(cues_path, out_wav_path):
    spec = json.load(open(cues_path, "r", encoding="utf-8"))
    dur_sec = float(spec["duration_sec"])
    n_total = int(round(dur_sec * SR))
    master = np.zeros((n_total, 2), dtype=np.float32)

    manifest_p = os.path.join(_AUDIO_ASSETS, "manifest.json")
    asset_map = {}
    if os.path.isfile(manifest_p):
        m = json.load(open(manifest_p, "r", encoding="utf-8"))
        for item in m.get("assets", []):
            asset_map[item["id"]] = item

    for idx, cue in enumerate(spec["cues"]):
        t0 = float(cue["start_sec"])
        dur = float(cue["duration_sec"])
        aid = cue["asset_id"]
        vol = float(cue.get("volume", 0.5))
        fi = float(cue.get("fade_in_sec", 0.5))
        fo = float(cue.get("fade_out_sec", 0.5))
        pan0 = float(cue.get("pan_start", cue.get("pan", 0.0)))
        pan1 = float(cue.get("pan_end", pan0))
        dist_atten = float(cue.get("distance_attenuation", 1.0))
        pitch = float(cue.get("pitch_variation", 1.0))
        lp_hz = cue.get("lowpass_hz", None)

        i0 = max(0, int(round(t0 * SR)))
        n_clip = max(1, int(round(dur * SR)))
        i1 = min(n_total, i0 + n_clip)
        eff_n = i1 - i0
        if eff_n <= 0:
            continue

        wav_path = None
        if aid in asset_map and asset_map[aid].get("file"):
            cand = os.path.join(_ROOT, asset_map[aid]["file"])
            if os.path.isfile(cand) and os.path.getsize(cand) > 44:
                wav_path = cand

        if wav_path is not None:
            clip = _load_wav_stereo(wav_path, target_sr=SR)
            if len(clip) < eff_n:
                reps = int(math.ceil(eff_n / float(len(clip))))
                clip = np.tile(clip, (reps, 1))[:eff_n]
            else:
                clip = clip[:eff_n].copy()
        else:
            clip = _synthesize_asset(aid, eff_n, seed=10000 + idx * 137, pitch_ratio=pitch)

        if lp_hz is not None and float(lp_hz) < 0.45 * SR:
            clip = _iir_filter(clip, "lowpass", float(lp_hz), order=2, sr=SR)

        clip = _apply_fade(clip, fi, fo, sr=SR)
        clip = _apply_pan(clip, pan0, pan1)
        master[i0:i1] += clip * np.float32(vol * dist_atten)

    # Intentional silence windows
    for sw in spec.get("silence_windows", []):
        s0 = max(0, min(n_total, int(round(float(sw["start_sec"]) * SR))))
        s1 = max(0, min(n_total, int(round(float(sw["end_sec"]) * SR))))
        ramp = int(round(float(sw.get("ramp_sec", 0.35)) * SR))
        if s1 > s0:
            r0 = max(0, s0 - ramp)
            if s0 > r0:
                w_down = (0.5 * (1.0 + np.cos(np.pi * np.linspace(0.0, 1.0, s0 - r0)))).astype(np.float32)
                master[r0:s0] *= w_down[:, None]
            master[s0:s1] = 0.0
            r1 = min(n_total, s1 + ramp)
            if r1 > s1:
                w_up = (0.5 * (1.0 - np.cos(np.pi * np.linspace(0.0, 1.0, r1 - s1)))).astype(np.float32)
                master[s1:r1] *= w_up[:, None]

    # Master narration-pocket EQ (highpass 28 Hz + gentle -3.5 dB dip in 360-3100 Hz voice band)
    master = _iir_filter(master, "highpass", 28.0, order=2, sr=SR)
    voice_band = _iir_filter(master, "bandpass", [360.0, 3100.0], order=2, sr=SR)
    master -= np.float32(0.34) * voice_band
    del voice_band

    # Re-zero strict silence windows so filter ringing doesn't bleed into pure silence
    for sw in spec.get("silence_windows", []):
        s0 = max(0, min(n_total, int(round(float(sw["start_sec"]) * SR))))
        s1 = max(0, min(n_total, int(round(float(sw["end_sec"]) * SR))))
        if s1 > s0:
            master[s0:s1] = 0.0

    rms_all = float(np.sqrt(np.mean(master * master, dtype=np.float64)))
    if rms_all > 1e-6:
        target_rms = 10.0 ** (-20.5 / 20.0)
        master *= np.float32(min(1.8, target_rms / rms_all))
    master = _soft_limiter(master, ceiling_db=-1.5)
    master = _apply_fade(master, 0.15, 0.45, sr=SR)

    os.makedirs(os.path.dirname(os.path.abspath(out_wav_path)), exist_ok=True)
    assert np.isfinite(master).all(), 'Non-finite samples in audio master!'
    pcm = np.clip(np.round(master * 32767.0), -32768, 32767).astype(np.int16)
    with wave.open(out_wav_path, "wb") as wf:
        wf.setnchannels(2)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm.tobytes())

    peak_db = 20.0 * math.log10(max(1e-9, float(np.max(np.abs(master)))))
    rms_db = 20.0 * math.log10(max(1e-9, float(np.sqrt(np.mean(master * master, dtype=np.float64)))))
    sil_db = 20.0 * math.log10(max(1e-9, float(np.max(np.abs(master[int(215.0 * SR):int(216.1 * SR)])))))
    tap_db = 20.0 * math.log10(max(1e-9, float(np.max(np.abs(master[int(187.75 * SR):int(187.85 * SR)])))))
    clipped = int(np.sum(np.abs(pcm) >= 32767))
    return {
        "path": out_wav_path,
        "sample_rate": SR,
        "channels": 2,
        "duration_sec": round(n_total / float(SR), 3),
        "peak_dbfs": round(peak_db, 2),
        "rms_dbfs": round(rms_db, 2),
        "seq10_silence_peak_dbfs": round(sil_db, 2),
        "seq08_tap_peak_dbfs": round(tap_db, 2),
        "clipped_samples": clipped,
        "cue_count": len(spec["cues"]),
    }
