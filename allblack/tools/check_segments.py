"""ALLBLACK Recovery Segment Inspector — verifies existing segments & outputs missing/invalid jobs JSON."""
import os
import sys
import json
import argparse

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ALLBLACK = os.path.join(ROOT, "allblack")
sys.path.insert(0, ALLBLACK)
from tools.render import load_config, build_frame_list, compute_segment_ranges
from tools.validate import validate_video


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--episode", required=True)
    ap.add_argument("--part", required=True)
    ap.add_argument("--quality", required=True)
    ap.add_argument("--segments", type=int, required=True)
    ap.add_argument("--seg-dir", required=True)
    ap.add_argument("--start-sec", type=float, default=0.0)
    ap.add_argument("--duration-sec", type=float, default=0.0)
    args = ap.parse_args()

    parts = ["part1", "part2", "part3"] if args.part == "all" else (["part1", "part2"] if args.part == "both" else [args.part])
    missing = []
    valid_count = 0
    for pt in parts:
        cfg = load_config(args.episode, pt)
        times, w, h, fps, _ = build_frame_list(cfg, args.quality, args.start_sec, args.duration_sec)
        ranges = compute_segment_ranges(times, args.segments, cfg)
        for job_id, (i0, i1) in enumerate(ranges):
            sp = os.path.join(args.seg_dir, f"{args.episode}_{pt}_seg{job_id:03d}.mp4")
            ok = False
            if os.path.isfile(sp):
                try:
                    validate_video(sp, i1 - i0, w, h, fps)
                    ok = True
                except Exception as e:
                    print(f"INVALID SEGMENT {pt} seg{job_id:03d}: {e}", file=sys.stderr)
            if ok:
                valid_count += 1
            else:
                missing.append({"part": pt, "job": job_id})

    print(json.dumps({"valid": valid_count, "missing": missing}))


if __name__ == "__main__":
    main()
