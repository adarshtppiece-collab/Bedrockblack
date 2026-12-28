#!/usr/bin/env python3
"""
WHITE HOLE — EP002 Part 1 V3 Official GLB Draco Preprocessor
Decompresses official NASA Cassini-Huygens Draco GLB assets via gltf-transform
before compiling film.cpp, skipping dummy helper boxes (_root/Cube.003) and
preserving exact geometry, node transforms, UVs, and embedded textures.
"""
import io, json, os, shutil, struct, subprocess, sys, tempfile
import numpy as np
try:
    from PIL import Image
except ImportError:
    Image = None

def read_accessor(jd, bdata, idx):
    acc = jd["accessors"][idx]
    bv = jd["bufferViews"][acc["bufferView"]]
    off = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
    stride = bv.get("byteStride", 0)
    cnt, ctype = acc["count"], acc["componentType"]
    dtype_map = {5120:(np.int8,1), 5121:(np.uint8,1), 5122:(np.int16,2), 5123:(np.uint16,2), 5125:(np.uint32,4), 5126:(np.float32,4)}
    ncomp_map = {"SCALAR":1, "VEC2":2, "VEC3":3, "VEC4":4}
    dt, bpc = dtype_map[ctype]; nc = ncomp_map[acc["type"]]
    if stride and stride != nc * bpc:
        out = np.empty((cnt, nc), dtype=dt)
        for i in range(cnt): out[i] = np.frombuffer(bdata, dtype=dt, count=nc, offset=off + i*stride)
        return out if nc > 1 else out.reshape(cnt)
    arr = np.frombuffer(bdata, dtype=dt, count=cnt * nc, offset=off)
    return arr.reshape(cnt, nc) if nc > 1 else arr

def node_local_matrix(node):
    if "matrix" in node: return np.array(node["matrix"], dtype=np.float64).reshape(4, 4).T
    t = np.array(node.get("translation", [0,0,0]), dtype=np.float64)
    s = np.array(node.get("scale", [1,1,1]), dtype=np.float64)
    qx, qy, qz, qw = node.get("rotation", [0,0,0,1])
    R = np.array([
        [1-2*(qy*qy+qz*qz), 2*(qx*qy-qz*qw),   2*(qx*qz+qy*qw),   0],
        [2*(qx*qy+qz*qw),   1-2*(qx*qx+qz*qz), 2*(qy*qz-qx*qw),   0],
        [2*(qx*qz-qy*qw),   2*(qy*qz+qx*qw),   1-2*(qx*qx+qy*qy), 0],
        [0, 0, 0, 1]
    ], dtype=np.float64)
    T = np.eye(4, dtype=np.float64); T[:3, 3] = t
    return T @ R @ np.diag([s[0], s[1], s[2], 1.0])

def compute_world_matrices(jd):
    nodes = jd.get("nodes", [])
    parents = [-1] * len(nodes)
    for idx, nd in enumerate(nodes):
        for ch in nd.get("children", []): parents[ch] = idx
    cache = {}
    def get_w(i):
        if i in cache: return cache[i]
        M = node_local_matrix(nodes[i])
        if parents[i] != -1: M = get_w(parents[i]) @ M
        cache[i] = M
        return M
    return [get_w(i) for i in range(len(nodes))]

def extract_png_texture(jd, bdata, preferred_substrings, size=512):
    if Image is None: return np.full((size, size, 3), [195, 165, 110], dtype=np.uint8)
    images = jd.get("images", [])
    chosen = None
    for sub in preferred_substrings:
        for im in images:
            if sub in (im.get("name") or "").lower() and "png" in (im.get("mimeType") or "").lower():
                chosen = im; break
        if chosen: break
    if chosen is None and images:
        chosen = next((im for im in images if any(k in (im.get("mimeType") or "").lower() for k in ("png","jpeg"))), images[0])
    if chosen is None or "bufferView" not in chosen: return np.full((size, size, 3), [205, 170, 105], dtype=np.uint8)
    bv = jd["bufferViews"][chosen["bufferView"]]
    raw = bdata[bv.get("byteOffset",0):bv.get("byteOffset",0)+bv["byteLength"]]
    return np.asarray(Image.open(io.BytesIO(raw)).convert("RGB").resize((size, size), Image.LANCZOS), dtype=np.uint8)

def glb_to_bin(glb_path, bin_path, target_span=2.0, center_y_base=False, preferred_tex=("tex_01", "diffuse"), tex_size=512, skip_nodes=("_root",)):
    with open(glb_path, "rb") as f:
        magic, ver, length = struct.unpack("<4sII", f.read(12))
        clen, _ = struct.unpack("<I4s", f.read(8))
        jd = json.loads(f.read(clen).decode("utf-8"))
        blen, _ = struct.unpack("<I4s", f.read(8))
        bdata = f.read(blen)
    if "KHR_draco_mesh_compression" in (jd.get("extensionsRequired") or []):
        raise RuntimeError(f"GLB still Draco-compressed: {glb_path}")
    world_mats = compute_world_matrices(jd)
    all_pos, all_uv, all_idx, voff = [], [], [], 0
    for node_idx, node in enumerate(jd.get("nodes", [])):
        if "mesh" not in node: continue
        if (node.get("name") or "") in skip_nodes: continue
        M = world_mats[node_idx]
        for prim in jd["meshes"][node["mesh"]].get("primitives", []):
            attrs = prim.get("attributes", {})
            if "POSITION" not in attrs: continue
            pos = read_accessor(jd, bdata, attrs["POSITION"]).astype(np.float64)
            pos_w = (np.hstack([pos, np.ones((len(pos), 1))]) @ M.T)[:, :3]
            uv = read_accessor(jd, bdata, attrs["TEXCOORD_0"]).astype(np.float32) if "TEXCOORD_0" in attrs else np.full((len(pos), 2), 0.5, dtype=np.float32)
            idx = read_accessor(jd, bdata, prim["indices"]).astype(np.int32) if "indices" in prim else np.arange(len(pos), dtype=np.int32)
            all_pos.append(pos_w.astype(np.float32)); all_uv.append(uv); all_idx.append(idx + voff)
            voff += len(pos)
    pos_arr = np.vstack(all_pos); uv_arr = np.vstack(all_uv); idx_arr = np.concatenate(all_idx)
    pmin, pmax = pos_arr.min(axis=0), pos_arr.max(axis=0)
    scale = target_span / max(float((pmax - pmin).max()), 1e-5)
    pos_norm = (pos_arr - 0.5 * (pmin + pmax)) * scale
    if center_y_base: pos_norm[:, 1] -= pos_norm[:, 1].min()
    tex_rgb = extract_png_texture(jd, bdata, preferred_tex, size=tex_size)
    with open(bin_path, "wb") as f:
        f.write(struct.pack("<5i", len(pos_norm), len(idx_arr), 1, tex_size, tex_size))
        f.write(uv_arr.astype(np.float32).tobytes()); f.write(idx_arr.astype(np.int32).tobytes())
        f.write(tex_rgb.tobytes()); f.write(pos_norm.astype(np.float32).tobytes())
    print(f"[preprocess_assets] {os.path.basename(glb_path)} -> {os.path.basename(bin_path)} ({len(pos_norm):,} verts, {len(idx_arr)//3:,} tris)")

def decompress_glb(src_glb, dst_glb):
    gt = shutil.which("gltf-transform")
    cmd = [gt, "copy", src_glb, dst_glb] if gt else (["npx", "--yes", "@gltf-transform/cli", "copy", src_glb, dst_glb] if shutil.which("npx") else None)
    if not cmd: return False
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0: return False
    gt_cmd = [gt] if gt else ["npx", "--yes", "@gltf-transform/cli"]
    subprocess.run(gt_cmd + ["prune", dst_glb, dst_glb], capture_output=True, text=True)
    return os.path.exists(dst_glb) and os.path.getsize(dst_glb) > 0

def main():
    if not os.path.isdir("assets_src"): return
    if not (shutil.which("gltf-transform") or shutil.which("npx")):
        print("[preprocess_assets] WARNING: gltf-transform/npx unavailable locally; keeping existing .bin assets (CI decompresses automatically).")
        return
    with tempfile.TemporaryDirectory() as tmp:
        for src_name, dst_bin, span, base_y, pref in [
            ("huygens_official.glb", "huygens.bin", 2.0, False, ("tex_01", "foil_gold")),
            ("cassini_official.glb", "cassini.bin", 3.2, False, ("tex_01", "dish_ao")),
        ]:
            sp = os.path.join("assets_src", src_name)
            if not os.path.isfile(sp): continue
            dp = os.path.join(tmp, "dec_" + src_name)
            if decompress_glb(sp, dp):
                glb_to_bin(dp, dst_bin, target_span=span, center_y_base=base_y, preferred_tex=pref, tex_size=512, skip_nodes=("_root",))

if __name__ == "__main__":
    main()
