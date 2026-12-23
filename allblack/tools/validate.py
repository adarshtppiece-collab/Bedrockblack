"""ALLBLACK Studio Validator — checks versions, asset checksums, episode configs, and rendered MP4 streams."""
import os
import sys
import json
import hashlib
import subprocess

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ALLBLACK = os.path.join(ROOT, "allblack")

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for ch in iter(lambda: f.read(65536), b""):
            h.update(ch)
    return h.hexdigest()

def validate_environment(episode="ep001", part="part1"):
    eng_m = json.load(open(os.path.join(ALLBLACK, "engine/manifest.json")))
    ast_m = json.load(open(os.path.join(ALLBLACK, "assets/manifest.json")))
    ep_m = json.load(open(os.path.join(ALLBLACK, f"episodes/{episode}/episode.json")))

    assert eng_m["engine_version"] == ep_m["required_engine_version"], (
        f"Engine version mismatch: installed {eng_m['engine_version']} != required {ep_m['required_engine_version']}"
    )
    assert ast_m["asset_library_version"] == ep_m["required_asset_version"], (
        f"Asset library mismatch: installed {ast_m['asset_library_version']} != required {ep_m['required_asset_version']}"
    )

    # Verify every registered asset exists and matches SHA-256
    missing = []
    bad_hash = []
    for item in ast_m["assets"]:
        p = os.path.join(ROOT, item["path"])
        if not os.path.isfile(p) or os.path.getsize(p) == 0:
            missing.append(item["path"])
        elif sha256_file(p) != item["sha256"]:
            bad_hash.append(item["path"])
    assert not missing, f"Missing required assets: {missing}"
    assert not bad_hash, f"Corrupted asset checksums: {bad_hash}"

    parts = ["part1", "part2", "part3"] if part == "all" else (["part1", "part2"] if part == "both" else [part])
    for pt in parts:
        pinfo = ep_m["parts"].get(pt)
        assert pinfo and pinfo.get("status") == "ready", f"Episode {episode} {pt} is not ready (status={pinfo})"
        for key in ("director", "timestamps", "cues", "config"):
            fp = os.path.join(ROOT, pinfo[key])
            assert os.path.isfile(fp) and os.path.getsize(fp) > 0, f"Missing episode file: {pinfo[key]}"

    print(f"OK: ALLBLACK Engine v{eng_m['engine_version']} | Assets v{ast_m['asset_library_version']} | {episode}/{part} verified ({len(ast_m['assets'])} assets).")

def validate_video(path, expected_frames, width, height, fps):
    out = subprocess.check_output([
        "ffprobe", "-v", "error", "-select_streams", "v:0",
        "-show_streams", "-of", "json", path,
    ])
    st = json.loads(out)["streams"][0]
    nb = int(st.get("nb_frames", 0))
    assert nb == expected_frames, f"Frame count mismatch in {path}: got {nb}, expected {expected_frames}"
    assert int(st["width"]) == width and int(st["height"]) == height, f"Resolution mismatch: {st['width']}x{st['height']}"
    assert st["codec_name"] == "h264", f"Expected h264, got {st['codec_name']}"
    assert st["pix_fmt"] == "yuv420p", f"Expected yuv420p, got {st['pix_fmt']}"
    assert abs(float(st["duration"]) - expected_frames / float(fps)) < 0.08, f"Duration drift in {path}"
    print(f"OK Video: {path} ({width}x{height} @ {fps}fps, {nb} frames, {st['codec_name']}/{st['pix_fmt']})")

if __name__ == "__main__":
    ep = sys.argv[1] if len(sys.argv) > 1 else "ep001"
    pt = sys.argv[2] if len(sys.argv) > 2 else "part1"
    validate_environment(ep, pt)
