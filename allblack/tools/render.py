"""ALLBLACK Production & Preview Renderer (deterministic parallel segment pipeline)."""
import os
import sys
import json
import math
import time
import shutil
import argparse
import importlib.util
import subprocess as sp
import numpy as np

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ALLBLACK = os.path.join(ROOT, "allblack")
sys.path.insert(0, ALLBLACK)
from tools.validate import validate_environment, validate_video


def load_part(episode, part):
    pdir = os.path.join(ALLBLACK, f"episodes/{episode}/{part}")
    cfg = json.load(open(os.path.join(pdir, "config.json")))
    spec = importlib.util.spec_from_file_location(f"director_{episode}_{part}", os.path.join(pdir, "director.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return cfg, mod


def build_frame_list(cfg, quality, start_sec=0.0, duration_sec=0.0):
    fps = 30 if quality == "production" else 15
    total_dur = float(cfg["duration_sec"])
    s0 = max(0.0, float(start_sec))
    s1 = total_dur if duration_sec <= 0.0 else min(total_dur, s0 + float(duration_sec))
    n_frames = max(1, int(math.ceil((s1 - s0) * fps)))
    times = [min(total_dur, s0 + i / float(fps)) for i in range(n_frames)]
    w = 1920 if quality == "production" else 960
    h = w * 9 // 16
    crf = int(cfg.get("crf", 16)) if quality == "production" else 20
    return times, w, h, fps, crf


def render_segment(episode, part, quality, segments, job_id, out_dir, start_sec=0.0, duration_sec=0.0):
    validate_environment(episode, part)
    cfg, director = load_part(episode, part)
    times, w, h, fps, crf = build_frame_list(cfg, quality, start_sec, duration_sec)
    n = len(times)
    i0 = n * job_id // segments
    i1 = n * (job_id + 1) // segments
    seg_times = times[i0:i1]
    assert seg_times, f"Empty segment {job_id}/{segments}"

    os.makedirs(out_dir, exist_ok=True)
    out_path = os.path.join(out_dir, f"{episode}_{part}_seg{job_id:03d}.mp4")

    cmd = [
        "ffmpeg", "-loglevel", "error", "-y",
        "-f", "rawvideo", "-pix_fmt", "rgb24",
        "-s", f"{w}x{h}", "-r", str(fps), "-i", "-",
        "-c:v", "libx264", "-threads", "2", "-preset", "fast",
        "-crf", str(crf), "-pix_fmt", "yuv420p", "-movflags", "+faststart",
        out_path,
    ]
    proc = sp.Popen(cmd, stdin=sp.PIPE)
    t0 = time.time()
    for idx, ts in enumerate(seg_times):
        if idx % 30 == 0:
            print(f"[{episode}/{part} seg {job_id:02d}/{segments}] frame {idx}/{len(seg_times)} (t={ts:.2f}s)", flush=True)
        rgb = director.render_frame(ts, w, h)
        proc.stdin.write(rgb.tobytes())
    proc.stdin.close()
    rc = proc.wait()
    assert rc == 0, f"ffmpeg failed with code {rc}"
    validate_video(out_path, len(seg_times), w, h, fps)
    print(f"Finished segment {job_id} in {time.time()-t0:.1f}s -> {out_path}")


def merge_part(episode, part, version, quality, segments, seg_dir, out_dir, start_sec=0.0, duration_sec=0.0, audio_path=None):
    cfg, _ = load_part(episode, part)
    times, w, h, fps, _ = build_frame_list(cfg, quality, start_sec, duration_sec)
    n = len(times)
    list_file = os.path.join(seg_dir, f"{episode}_{part}_concat.txt")
    total_expected = 0
    with open(list_file, "w") as f:
        for job_id in range(segments):
            i0 = n * job_id // segments
            i1 = n * (job_id + 1) // segments
            seg_path = os.path.abspath(os.path.join(seg_dir, f"{episode}_{part}_seg{job_id:03d}.mp4"))
            assert os.path.isfile(seg_path), f"Missing segment file: {seg_path}"
            validate_video(seg_path, i1 - i0, w, h, fps)
            total_expected += (i1 - i0)
            f.write(f"file '{seg_path}'\n")

    assert total_expected == n, f"Frame continuity error: {total_expected} != {n}"
    os.makedirs(out_dir, exist_ok=True)
    part_tag = part.capitalize().replace("part", "Part")
    out_mp4 = os.path.join(out_dir, f"ALLBLACK_{episode.upper()}_{part_tag}_{version}_{quality}.mp4")

    cmd = ["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", list_file]
    if audio_path and os.path.isfile(audio_path):
        cmd += ["-i", audio_path, "-map", "0:v:0", "-map", "1:a:0", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-shortest"]
    else:
        cmd += ["-c:v", "copy"]
    cmd += ["-movflags", "+faststart", out_mp4]
    sp.check_call(cmd)
    validate_video(out_mp4, n, w, h, fps)
    print(f"MERGED & VERIFIED: {out_mp4}")
    return out_mp4


def main():
    ap = argparse.ArgumentParser(description="ALLBLACK Studio Renderer")
    ap.add_argument("--action", required=True, choices=["render", "merge", "validate"])
    ap.add_argument("--episode", default="ep001")
    ap.add_argument("--part", default="part1")
    ap.add_argument("--version", default="V1")
    ap.add_argument("--quality", default="production", choices=["production", "preview"])
    ap.add_argument("--segments", type=int, default=20)
    ap.add_argument("--job", type=int, default=0)
    ap.add_argument("--start-sec", type=float, default=0.0)
    ap.add_argument("--duration-sec", type=float, default=0.0)
    ap.add_argument("--seg-dir", default="allblack_out/segments")
    ap.add_argument("--out-dir", default="allblack_out/final")
    ap.add_argument("--audio", default="")
    args = ap.parse_args()

    if args.action == "validate":
        validate_environment(args.episode, args.part)
    elif args.action == "render":
        render_segment(args.episode, args.part, args.quality, args.segments, args.job, args.seg_dir, args.start_sec, args.duration_sec)
    elif args.action == "merge":
        parts = ["part1", "part2"] if args.part == "both" else [args.part]
        outputs = []
        for pt in parts:
            outputs.append(merge_part(args.episode, pt, args.version, args.quality, args.segments, args.seg_dir, args.out_dir, args.start_sec, args.duration_sec, args.audio or None))
        if len(outputs) == 2:
            comb_list = os.path.join(args.seg_dir, f"{args.episode}_both_concat.txt")
            with open(comb_list, "w") as f:
                for p in outputs:
                    f.write(f"file '{os.path.abspath(p)}'\n")
            comb_out = os.path.join(args.out_dir, f"ALLBLACK_{args.episode.upper()}_FULL_{args.version}_{args.quality}.mp4")
            sp.check_call(["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", comb_list, "-c", "copy", "-movflags", "+faststart", comb_out])
            print(f"COMBINED FULL EPISODE: {comb_out}")


if __name__ == "__main__":
    main()
