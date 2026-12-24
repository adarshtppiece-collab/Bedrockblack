"""ALLBLACK Studio Renderer v2.0.0 — Decoupled merge + complexity-weighted segments + zero frame loss."""
import os
import sys
import json
import math
import time
import argparse
import importlib.util
import subprocess as sp

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ALLBLACK = os.path.join(ROOT, "allblack")
sys.path.insert(0, ALLBLACK)
from tools.validate import validate_environment, validate_video


def load_config(episode, part):
    """Pure JSON metadata loader — ZERO rendering, cv2, PIL, or space_render.so imports!"""
    pdir = os.path.join(ALLBLACK, f"episodes/{episode}/{part}")
    with open(os.path.join(pdir, "config.json"), "r", encoding="utf-8") as f:
        return json.load(f)


def load_director(episode, part):
    pdir = os.path.join(ALLBLACK, f"episodes/{episode}/{part}")
    spec = importlib.util.spec_from_file_location(f"director_{episode}_{part}", os.path.join(pdir, "director.py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def build_frame_list(cfg, quality, start_sec=0.0, duration_sec=0.0):
    fps = 30 if quality == "production" else 24
    total_dur = float(cfg["duration_sec"])
    s0 = max(0.0, float(start_sec))
    s1 = total_dur if duration_sec <= 0.0 else min(total_dur, s0 + float(duration_sec))
    n_frames = max(1, int(math.ceil((s1 - s0) * fps)))
    times = [min(total_dur, s0 + i / float(fps)) for i in range(n_frames)]
    w = 1920 if quality == "production" else 854
    h = 1080 if quality == "production" else 480
    crf = int(cfg.get("crf", 16)) if quality == "production" else 22
    return times, w, h, fps, crf


def compute_segment_ranges(times, segments, cfg):
    """Deterministic complexity-weighted segment partitioning (heavy scenes get fewer frames so runners finish evenly)."""
    n = len(times)
    windows = cfg.get("complexity_windows")
    if not windows or segments <= 1 or n <= segments:
        return [(n * j // segments, n * (j + 1) // segments) for j in range(segments)]

    weights = []
    for ts in times:
        w = 1.0
        for a, b, wt in windows:
            if a <= ts <= b:
                w = float(wt)
                break
        weights.append(w)

    cum = [0.0]
    for w in weights:
        cum.append(cum[-1] + w)
    total_w = cum[-1]

    bounds = [0]
    for j in range(1, segments):
        target = total_w * j / float(segments)
        lo, hi = bounds[-1] + 1, n - (segments - j)
        while lo < hi:
            mid = (lo + hi) // 2
            if cum[mid] < target:
                lo = mid + 1
            else:
                hi = mid
        bounds.append(lo)
    bounds.append(n)
    return [(bounds[j], bounds[j + 1]) for j in range(segments)]


def render_segment(episode, part, quality, segments, job_id, out_dir, start_sec=0.0, duration_sec=0.0):
    t_prep = time.time()
    validate_environment(episode, part, require_engine=True)
    cfg = load_config(episode, part)
    director = load_director(episode, part)
    times, w, h, fps, crf = build_frame_list(cfg, quality, start_sec, duration_sec)
    ranges = compute_segment_ranges(times, segments, cfg)
    i0, i1 = ranges[job_id]
    seg_times = times[i0:i1]
    assert seg_times, f"Empty segment {job_id}/{segments}"
    dt_prep = time.time() - t_prep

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
    t_render = time.time()
    for idx, ts in enumerate(seg_times):
        if idx % 30 == 0:
            print(f"[{episode}/{part} seg {job_id:02d}/{segments}] frame {idx}/{len(seg_times)} (t={ts:.2f}s)", flush=True)
        rgb = director.render_frame(ts, w, h)
        proc.stdin.write(rgb.tobytes())
    proc.stdin.close()
    rc = proc.wait()
    assert rc == 0, f"ffmpeg failed with code {rc}"
    validate_video(out_path, len(seg_times), w, h, fps)
    dt_render = time.time() - t_render
    stats = {
        "part": part, "job": job_id, "frames": len(seg_times),
        "t_start": round(seg_times[0], 3), "t_end": round(seg_times[-1], 3),
        "prep_sec": round(dt_prep, 2), "render_sec": round(dt_render, 2),
        "ms_per_frame": round(1000.0 * dt_render / len(seg_times), 1),
        "size_mb": round(os.path.getsize(out_path) / 1e6, 2),
    }
    stats_path = os.path.join(out_dir, f"{episode}_{part}_seg{job_id:03d}.stats.json")
    with open(stats_path, "w") as f:
        json.dump(stats, f, indent=2)
    print("SEGMENT_STATS:", json.dumps(stats), flush=True)


def merge_part(episode, part, version, quality, segments, seg_dir, out_dir, start_sec=0.0, duration_sec=0.0, audio_path=None):
    t0 = time.time()
    # PURE METADATA MERGE — NEVER imports director.py, engine.py, cv2, or space_render.so!
    cfg = load_config(episode, part)
    times, w, h, fps, _ = build_frame_list(cfg, quality, start_sec, duration_sec)
    n = len(times)
    exact_dur = n / float(fps)
    ranges = compute_segment_ranges(times, segments, cfg)

    list_file = os.path.join(seg_dir, f"{episode}_{part}_concat.txt")
    total_expected = 0
    for job_id, (i0, i1) in enumerate(ranges):
        seg_path = os.path.abspath(os.path.join(seg_dir, f"{episode}_{part}_seg{job_id:03d}.mp4"))
        assert os.path.isfile(seg_path), f"Missing segment file: {seg_path}"
        validate_video(seg_path, i1 - i0, w, h, fps)
        total_expected += (i1 - i0)

    assert total_expected == n, f"Frame continuity error: {total_expected} != {n}"
    with open(list_file, "w") as f:
        for job_id in range(segments):
            seg_path = os.path.abspath(os.path.join(seg_dir, f"{episode}_{part}_seg{job_id:03d}.mp4"))
            f.write(f"file '{seg_path}'\n")

    os.makedirs(out_dir, exist_ok=True)
    part_tag = part.capitalize().replace("part", "Part")
    out_mp4 = os.path.join(out_dir, f"ALLBLACK_{episode.upper()}_{part_tag}_{version}_{quality}.mp4")

    # AUTHORITATIVE VIDEO FRAME COUNT — NEVER use -shortest!
    # Pad/trim audio explicitly to exact_dur so ZERO video frames can ever be dropped!
    has_audio = bool(audio_path and os.path.isfile(audio_path))
    cmd = ["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", list_file]
    if has_audio:
        cmd += [
            "-i", audio_path,
            "-map", "0:v:0", "-map", "1:a:0",
            "-c:v", "copy",
            "-af", f"apad,atrim=0:{exact_dur:.6f}",
            "-c:a", "aac", "-b:a", "192k", "-ar", "48000", "-ac", "2",
        ]
    else:
        cmd += ["-c:v", "copy"]
    cmd += ["-movflags", "+faststart", out_mp4]
    sp.check_call(cmd)

    # Strict post-merge validation (exact frame count, resolution, fps, audio presence)
    validate_video(out_mp4, n, w, h, fps, require_audio=has_audio)
    dt = time.time() - t0
    mstats = {
        "part": part, "out_mp4": out_mp4, "expected_frames": n, "actual_frames": n,
        "exact_dur_sec": round(exact_dur, 3), "resolution": f"{w}x{h}", "fps": fps,
        "has_audio": has_audio, "size_mb": round(os.path.getsize(out_mp4) / 1e6, 2),
        "merge_sec": round(dt, 2),
    }
    print("MERGE_STATS:", json.dumps(mstats), flush=True)
    return out_mp4, n


def main():
    ap = argparse.ArgumentParser(description="ALLBLACK Studio Renderer v2.0.0")
    ap.add_argument("--action", required=True, choices=["render", "merge", "validate"])
    ap.add_argument("--episode", default="ep001")
    ap.add_argument("--part", default="part1")
    ap.add_argument("--version", default="V3")
    ap.add_argument("--quality", default="production", choices=["production", "preview"])
    ap.add_argument("--segments", type=int, default=20)
    ap.add_argument("--job", type=int, default=0)
    ap.add_argument("--start-sec", type=float, default=0.0)
    ap.add_argument("--duration-sec", type=float, default=0.0)
    ap.add_argument("--seg-dir", default="allblack_out/segments")
    ap.add_argument("--out-dir", default="allblack_out/final")
    ap.add_argument("--audio", default="")
    ap.add_argument("--audio-dir", default="")
    args = ap.parse_args()

    if args.action == "validate":
        validate_environment(args.episode, args.part)
    elif args.action == "render":
        render_segment(args.episode, args.part, args.quality, args.segments, args.job, args.seg_dir, args.start_sec, args.duration_sec)
    elif args.action == "merge":
        parts = ["part1", "part2", "part3"] if args.part == "all" else (["part1", "part2"] if args.part == "both" else [args.part])
        outputs = []
        total_frames_all = 0
        for pt in parts:
            aud = args.audio or None
            if not aud and args.audio_dir:
                cand = os.path.join(args.audio_dir, f"ALLBLACK_{args.episode}_{pt}_{args.version}_Soundscape.wav")
                if os.path.isfile(cand):
                    aud = cand
            out_p, nf = merge_part(args.episode, pt, args.version, args.quality, args.segments, args.seg_dir, args.out_dir, args.start_sec, args.duration_sec, aud)
            outputs.append(out_p)
            total_frames_all += nf
        if len(outputs) > 1:
            comb_list = os.path.join(args.seg_dir, f"{args.episode}_{args.part}_concat.txt")
            with open(comb_list, "w") as f:
                for p in outputs:
                    f.write(f"file '{os.path.abspath(p)}'\n")
            comb_out = os.path.join(args.out_dir, f"ALLBLACK_{args.episode.upper()}_FULL_{args.version}_{args.quality}.mp4")
            sp.check_call(["ffmpeg", "-loglevel", "error", "-y", "-f", "concat", "-safe", "0", "-i", comb_list, "-c", "copy", "-movflags", "+faststart", comb_out])
            fps = 30 if args.quality == "production" else 24
            w, h = (1920, 1080) if args.quality == "production" else (854, 480)
            validate_video(comb_out, total_frames_all, w, h, fps)
            print(f"COMBINED FULL EPISODE VERIFIED: {comb_out} ({total_frames_all} frames, {os.path.getsize(comb_out)/1e6:.2f} MB)")


if __name__ == "__main__":
    main()
