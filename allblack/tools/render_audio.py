"""ALLBLACK Independent Continuous Soundscape Renderer (48 kHz Stereo WAV)."""
import os, sys, json, argparse

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ALLBLACK = os.path.join(ROOT, "allblack")
sys.path.insert(0, ALLBLACK)
from engine.audio_engine import render_soundscape

def main():
    ap = argparse.ArgumentParser(description="Render continuous ALLBLACK soundscape WAV")
    ap.add_argument("--episode", default="ep001")
    ap.add_argument("--part", default="part1")
    ap.add_argument("--version", default="V2")
    ap.add_argument("--out", default="")
    args = ap.parse_args()
    cues_path = os.path.join(ALLBLACK, f"episodes/{args.episode}/{args.part}/sound_cues.json")
    assert os.path.isfile(cues_path), f"Missing sound_cues.json: {cues_path}"
    part_tag = args.part.capitalize().replace("part", "Part")
    out_wav = args.out or os.path.join(ROOT, f"allblack_out/audio/ALLBLACK_{args.episode.upper()}_{part_tag}_{args.version}_Soundscape.wav")
    qc = render_soundscape(cues_path, out_wav)
    print("AUDIO QC:", json.dumps(qc, indent=2))
    assert qc["clipped_samples"] == 0, f"Clipping: {qc}"
    assert qc["peak_dbfs"] <= -1.3, f"Peak too hot: {qc}"

if __name__ == "__main__":
    main()
