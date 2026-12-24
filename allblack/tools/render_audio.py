"""ALLBLACK Audio Renderer v2.0.0 — Exact video-frame-locked 48 kHz stereo WAV generator."""
import os
import sys
import json
import math
import time
import argparse

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ALLBLACK = os.path.join(ROOT, "allblack")
sys.path.insert(0, ALLBLACK)
from engine.audio_engine import render_soundscape


def main():
    ap = argparse.ArgumentParser(description="ALLBLACK 48kHz Audio Renderer v2.0.0")
    ap.add_argument("--episode", required=True)
    ap.add_argument("--part", required=True)
    ap.add_argument("--version", default="V3")
    ap.add_argument("--quality", default="production", choices=["production", "preview"])
    ap.add_argument("--start-sec", type=float, default=0.0)
    ap.add_argument("--duration-sec", type=float, default=0.0)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()

    t0 = time.time()
    pdir = os.path.join(ALLBLACK, f"episodes/{args.episode}/{args.part}")
    cfg = json.load(open(os.path.join(pdir, "config.json")))
    cues = json.load(open(os.path.join(pdir, "sound_cues.json")))

    fps = 30 if args.quality == "production" else 24
    total_dur = float(cfg["duration_sec"])
    s0 = max(0.0, float(args.start_sec))
    s1 = total_dur if args.duration_sec <= 0.0 else min(total_dur, s0 + float(args.duration_sec))
    n_frames = max(1, int(math.ceil((s1 - s0) * fps)))
    exact_video_dur = n_frames / float(fps)

    # Lock audio duration to exact authoritative video duration (NEVER shorter than video!)
    cues["duration_sec"] = exact_video_dur
    if s0 > 0.0:
        shifted = []
        for c in cues.get("cues", []):
            ns = float(c["start_sec"]) - s0
            ne = ns + float(c["duration_sec"])
            if ne > 0.0 and ns < exact_video_dur:
                cc = dict(c)
                if ns < 0.0:
                    cc["duration_sec"] = ne
                    cc["start_sec"] = 0.0
                else:
                    cc["start_sec"] = ns
                shifted.append(cc)
        cues["cues"] = shifted

    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    tmp_cues = args.out + ".cues.tmp.json"
    with open(tmp_cues, "w") as f:
        json.dump(cues, f)
    try:
        qc = render_soundscape(tmp_cues, args.out)
    finally:
        if os.path.exists(tmp_cues):
            os.remove(tmp_cues)

    qc["elapsed_sec"] = round(time.time() - t0, 2)
    qc["locked_video_frames"] = n_frames
    qc["locked_video_fps"] = fps
    print("AUDIO QC:", json.dumps(qc, indent=2))


if __name__ == "__main__":
    main()
