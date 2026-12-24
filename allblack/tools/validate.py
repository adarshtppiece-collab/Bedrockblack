"""ALLBLACK Studio Validator v2.0.0 — Decoupled pure-Python + ffprobe validator."""
import os
import sys
import json
import hashlib
import subprocess as sp

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ALLBLACK = os.path.join(ROOT, "allblack")


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def _resolve_parts(part_arg):
    if part_arg == "all":
        return ["part1", "part2", "part3"]
    if part_arg == "both":
        return ["part1", "part2"]
    return [part_arg]


def validate_environment(episode="ep001", part="all", require_engine=False):
    eng_m = json.load(open(os.path.join(ALLBLACK, "engine/manifest.json")))
    ast_m = json.load(open(os.path.join(ALLBLACK, "assets/manifest.json")))
    ep_m = json.load(open(os.path.join(ALLBLACK, f"episodes/{episode}/episode.json")))

    assert eng_m["engine_version"] == ep_m["required_engine_version"], (
        f"Engine version mismatch: installed {eng_m['engine_version']} != required {ep_m['required_engine_version']}"
    )
    assert ast_m["asset_library_version"] == ep_m["required_asset_version"], (
        f"Asset version mismatch: installed {ast_m['asset_library_version']} != required {ep_m['required_asset_version']}"
    )

    if require_engine:
        so_path = os.path.join(ALLBLACK, "engine/space_render.so")
        assert os.path.isfile(so_path), f"Missing compiled engine {so_path}. Run: bash allblack/engine/build.sh"

    for item in ast_m["assets"]:
        p = os.path.join(ROOT, item["path"])
        assert os.path.isfile(p), f"Missing asset: {item['path']}"
        if item.get("sha256"):
            got = sha256_file(p)
            assert got == item["sha256"], f"Asset checksum mismatch for {item['path']}: {got} != {item['sha256']}"

    parts = _resolve_parts(part)
    for pt in parts:
        pdir = os.path.join(ALLBLACK, f"episodes/{episode}/{pt}")
        for req in ("config.json", "cues.json", "timestamps.txt", "director.py", "sound_cues.json"):
            rp = os.path.join(pdir, req)
            assert os.path.isfile(rp), f"Missing required episode file: {rp}"
        cfg = json.load(open(os.path.join(pdir, "config.json")))
        assert float(cfg["duration_sec"]) > 0.0, f"Invalid duration_sec in {pt}/config.json"

    print(
        f"OK: ALLBLACK Engine v{eng_m['engine_version']} | Assets v{ast_m['asset_library_version']} | "
        f"{episode}/{part} verified ({len(ast_m['assets'])} assets)."
    )
    return eng_m, ast_m, ep_m


def probe_video(path):
    """Lightweight ffprobe video inspector (zero OpenCV/NumPy dependency)."""
    cmd = [
        "ffprobe", "-v", "error", "-select_streams", "v:0",
        "-count_frames",
        "-show_entries", "stream=width,height,r_frame_rate,nb_read_frames,nb_frames,codec_name",
        "-of", "json", path,
    ]
    out = sp.check_output(cmd, text=True)
    data = json.loads(out)
    streams = data.get("streams") or []
    assert streams, f"No video stream in {path}"
    st = streams[0]
    w = int(st["width"])
    h = int(st["height"])
    fr_num, fr_den = st["r_frame_rate"].split("/")
    fps = float(fr_num) / float(fr_den)
    nf_raw = st.get("nb_read_frames") or st.get("nb_frames")
    n_frames = int(nf_raw)
    codec = st.get("codec_name", "")
    return w, h, fps, n_frames, codec


def validate_video(path, expected_frames, expected_w, expected_h, expected_fps, require_audio=False):
    assert os.path.isfile(path) and os.path.getsize(path) > 1000, f"Video missing or empty: {path}"
    w, h, fps, n_frames, codec = probe_video(path)
    assert (w, h) == (expected_w, expected_h), f"Resolution mismatch in {path}: got {w}x{h}, expected {expected_w}x{expected_h}"
    assert abs(fps - expected_fps) < 0.05, f"FPS mismatch in {path}: got {fps:.3f}, expected {expected_fps}"
    assert n_frames == expected_frames, f"Frame count mismatch in {path}: got {n_frames}, expected {expected_frames}"
    if require_audio:
        a_out = sp.check_output([
            "ffprobe", "-v", "error", "-select_streams", "a:0",
            "-show_entries", "stream=codec_name,sample_rate,channels",
            "-of", "json", path,
        ], text=True)
        astreams = json.loads(a_out).get("streams") or []
        assert astreams, f"Missing expected audio stream in {path}"
    return True


if __name__ == "__main__":
    ep = sys.argv[1] if len(sys.argv) > 1 else "ep001"
    pt = sys.argv[2] if len(sys.argv) > 2 else "all"
    req_eng = ("--require-engine" in sys.argv)
    validate_environment(ep, pt, require_engine=req_eng)
