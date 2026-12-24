"""
ALLBLACK EP001 — Shared Persistent World State (v2.0.0)
Single source of truth across Part 1, Part 2, and Part 3:
  1. Authoritative durations: Audio end + 2.500s exact freeze hold on final frame.
  2. Pixel-identical cross-part handoffs:
       Part 1 end (269.660..272.160s) == Part 2 start (0.000s) [MAD = 0.0000]
       Part 2 end (387.760..390.260s) == Part 3 start (0.000s) [MAD = 0.0000]
  3. Dense multiscale 3D ice particle distributions replacing close-up flat ring floors.
  4. Persistent cached particle arrays (ZERO per-frame default_rng calls / ZERO popping).
  5. Deterministic 3D trajectory clearance (ZERO hero-rock ghosting through background ice).
  6. Accurate NASA/JPL PIA21056 Jan 2017 narrow wispy Daphnis dust-grain streamer.
"""
import math
import numpy as np

HOLD_SEC = 2.500
P1_AUDIO_SEC = 269.660
P2_AUDIO_SEC = 387.760
P3_AUDIO_SEC = 416.920

P1_DURATION_SEC = P1_AUDIO_SEC + HOLD_SEC  # 272.160s -> 8,165 frames @ 30 FPS
P2_DURATION_SEC = P2_AUDIO_SEC + HOLD_SEC  # 390.260s -> 11,708 frames @ 30 FPS
P3_DURATION_SEC = P3_AUDIO_SEC + HOLD_SEC  # 419.420s -> 12,583 frames @ 30 FPS

DAPHNIS_Z_BOUNDARY = 0.32 * (P1_AUDIO_SEC - 250.44)  # 6.1504
P1_P2_HERO_CHUNK_POS = np.array([-12.0, 0.0, DAPHNIS_Z_BOUNDARY + 5.8], dtype=np.float32)

_WORLD_CACHE = {}


def clear_sphere_corridor(pos, center, min_radius):
    """Deterministically push any background particle outside a 3D safety sphere (prevents ghosting/clipping)."""
    c = np.asarray(center, dtype=np.float32)
    d = pos - c
    dist2 = np.sum(d * d, axis=1)
    r2 = float(min_radius * min_radius)
    mask = dist2 < r2
    if np.any(mask):
        dm = d[mask]
        norm = np.sqrt(np.maximum(dist2[mask], 1e-6))[:, None]
        zero_m = (norm[:, 0] < 1e-3)
        if np.any(zero_m):
            dm[zero_m] = np.array([0.0, 1.0, 0.0], dtype=np.float32)
            norm[zero_m] = 1.0
        pos = pos.copy()
        pos[mask] = c + (dm / norm) * float(min_radius)
    return pos


def get_keeler_multiscale_field():
    if "keeler_multi" in _WORLD_CACHE:
        return _WORLD_CACHE["keeler_multi"]
    rng = np.random.default_rng(20050509)
    N = 5200
    side = np.where(np.arange(N) < N // 2, -1.0, 1.0).astype(np.float32)
    z = rng.uniform(-190.0, 190.0, size=N).astype(np.float32)
    tier = rng.uniform(0.0, 1.0, size=N)
    u_depth = np.where(
        tier < 0.48,
        np.abs(rng.normal(2.5, 4.5, size=N)),
        np.power(rng.uniform(0.0, 1.0, size=N), 1.25) * 95.0,
    ).astype(np.float32)
    u_depth = np.clip(u_depth, -1.8, 98.0)
    y = np.clip(rng.normal(0.0, 0.56, size=N), -2.2, 2.2).astype(np.float32)
    rad = np.where(
        tier < 0.38,
        0.16 + 0.34 * rng.uniform(0.0, 1.0, size=N),
        np.where(
            tier < 0.80,
            0.30 + 0.72 * np.power(rng.uniform(0.0, 1.0, size=N), 2.0),
            0.55 + 1.35 * np.power(rng.uniform(0.0, 1.0, size=N), 2.4),
        ),
    ).astype(np.float32)
    scales = np.stack([
        rad * rng.uniform(0.75, 1.35, size=N),
        rad * rng.uniform(0.48, 0.92, size=N),
        rad * rng.uniform(0.75, 1.35, size=N),
    ], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 2.0 * math.pi, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.22, 0.22, size=(N, 3)).astype(np.float32)
    lum = rng.uniform(0.66, 0.92, size=(N, 1)).astype(np.float32)
    cols = np.clip(np.hstack([lum * 0.94, lum * 0.97, lum * 1.03]), 0.48, 0.95).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {
        "side": side, "z": z, "depth": u_depth, "y": y,
        "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch,
    }
    _WORLD_CACHE["keeler_multi"] = data
    return data


def get_daphnis_jan2017_streamer():
    if "daphnis_streamer" in _WORLD_CACHE:
        return _WORLD_CACHE["daphnis_streamer"]
    rng = np.random.default_rng(20170116)
    nt = 460
    u_th = np.power(rng.uniform(0.0, 1.0, size=nt), 1.05).astype(np.float32)
    x_curve = (-3.0 - 9.2 * np.power(u_th, 1.30) + rng.normal(0.0, 0.12 + 0.58 * u_th, size=nt)).astype(np.float32)
    z_rel = (-2.6 - u_th * 35.0).astype(np.float32)
    y_rel = rng.normal(0.0, 0.07 + 0.18 * u_th, size=nt).astype(np.float32)
    tr = (0.04 + 0.065 * (1.0 - 0.5 * u_th) * rng.uniform(0.5, 1.2, size=nt)).astype(np.float32)
    scales = np.stack([tr, tr * 0.65, tr], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 6.28, size=(nt, 3)).astype(np.float32)
    fade_c = (0.80 - 0.52 * u_th)[:, None].astype(np.float32)
    cols = np.clip(np.hstack([fade_c * 0.93, fade_c * 0.96, fade_c * 1.02]), 0.14, 0.90).astype(np.float32)
    arch = rng.integers(0, 12, size=nt, dtype=np.int32)
    data = {"x": x_curve, "y": y_rel, "z_rel": z_rel, "scales": scales, "rot0": rot0, "cols": cols, "arch": arch}
    _WORLD_CACHE["daphnis_streamer"] = data
    return data


def get_propeller_multiscale_field():
    if "prop_multi" in _WORLD_CACHE:
        return _WORLD_CACHE["prop_multi"]
    rng = np.random.default_rng(19090725)
    N = 4200
    x = rng.uniform(-62.0, 62.0, size=N).astype(np.float32)
    z = rng.uniform(-125.0, 125.0, size=N).astype(np.float32)
    y = np.clip(rng.normal(0.0, 0.50, size=N), -1.6, 1.6).astype(np.float32)
    in_b1 = (z > 2.0) & (z < 68.0) & (np.abs(x + 6.5) < 3.8)
    x[in_b1] += np.where(x[in_b1] + 6.5 >= 0, 4.2, -4.2)
    in_b2 = (z < -2.0) & (z > -68.0) & (np.abs(x - 6.5) < 3.8)
    x[in_b2] += np.where(x[in_b2] - 6.5 >= 0, 4.2, -4.2)
    rad = (0.18 + 0.85 * np.power(rng.uniform(0.0, 1.0, size=N), 2.25)).astype(np.float32)
    scales = np.stack([rad * 1.12, rad * 0.62, rad * 1.12], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 6.28, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.35, 0.35, size=(N, 3)).astype(np.float32)
    on_ridge = ((z > 2.0) & (z < 68.0) & (np.abs(np.abs(x + 6.5) - 5.2) < 2.2)) | \
               ((z < -2.0) & (z > -68.0) & (np.abs(np.abs(x - 6.5) - 5.2) < 2.2))
    lum = np.where(on_ridge, rng.uniform(0.84, 0.98, size=N), rng.uniform(0.62, 0.88, size=N))[:, None].astype(np.float32)
    cols = np.clip(np.hstack([lum * 0.94, lum * 0.97, lum * 1.02]), 0.48, 0.98).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"x": x, "y": y, "z": z, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _WORLD_CACHE["prop_multi"] = data
    return data


def get_backlit_finale_field():
    if "backlit_finale" in _WORLD_CACHE:
        return _WORLD_CACHE["backlit_finale"]
    rng = np.random.default_rng(20090811)
    n_s = 580
    u = rng.uniform(-1.0, 1.0, size=n_s).astype(np.float32)
    x_s = u * 48.0
    z_s = 115.0 + rng.normal(0.0, 3.8, size=n_s).astype(np.float32) + u * 8.0
    y_s = 6.8 + 0.055 * x_s + rng.normal(0.0, 1.35, size=n_s).astype(np.float32)
    r_s = (0.14 + 0.42 * np.power(rng.uniform(0.0, 1.0, size=n_s), 2.4)).astype(np.float32)
    n_b = 1820
    x_b = rng.uniform(-85.0, 85.0, size=n_b).astype(np.float32)
    z_b = rng.uniform(-15.0, 165.0, size=n_b).astype(np.float32)
    y_b = rng.normal(0.15, 0.65, size=n_b).astype(np.float32)
    r_b = (0.18 + 0.68 * np.power(rng.uniform(0.0, 1.0, size=n_b), 2.45)).astype(np.float32)
    x = np.concatenate([x_s, x_b])
    y = np.concatenate([y_s, y_b])
    z = np.concatenate([z_s, z_b])
    r = np.concatenate([r_s, r_b])
    scales = np.stack([r * 1.1, r * 0.72, r * 1.1], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 6.28, size=(n_s + n_b, 3)).astype(np.float32)
    omega = rng.uniform(-0.45, 0.45, size=(n_s + n_b, 3)).astype(np.float32)
    col_s = np.tile(np.array([[0.95, 0.94, 0.92]], dtype=np.float32), (n_s, 1)) * rng.uniform(0.75, 1.0, (n_s, 1)).astype(np.float32)
    col_b = np.tile(np.array([[0.28, 0.31, 0.36]], dtype=np.float32), (n_b, 1)) * rng.uniform(0.65, 1.0, (n_b, 1)).astype(np.float32)
    cols = np.vstack([col_s, col_b]).astype(np.float32)
    arch = rng.integers(0, 12, size=n_s + n_b, dtype=np.int32)
    data = {"x": x, "y": y, "z": z, "n_s": n_s, "u": u, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _WORLD_CACHE["backlit_finale"] = data
    return data


def get_cassini_div_field():
    if "cassini_div" in _WORLD_CACHE:
        return _WORLD_CACHE["cassini_div"]
    rng_d = np.random.default_rng(202607)
    nd = 1150
    rib = rng_d.integers(0, 3, size=nd)
    dz_pos = np.where(rib == 0, rng_d.normal(-2006.0, 2.2, nd),
             np.where(rib == 1, rng_d.normal(-1982.0, 2.0, nd),
                      rng_d.uniform(-1975.0, -1952.0, nd))).astype(np.float32)
    dx_pos = rng_d.uniform(-90.0, 90.0, nd).astype(np.float32)
    dy_pos = rng_d.normal(0.0, 0.8, nd).astype(np.float32)
    dr = (0.20 + 0.55 * np.power(rng_d.uniform(0, 1, nd), 2.5)).astype(np.float32)
    pos = np.stack([dx_pos, dy_pos, dz_pos], axis=1).astype(np.float32)
    sc = np.stack([dr, dr * 0.65, dr], axis=1).astype(np.float32)
    rot0 = rng_d.uniform(0, 6.28, (nd, 3)).astype(np.float32)
    lum = rng_d.uniform(0.64, 0.90, (nd, 1)).astype(np.float32)
    col = np.clip(np.hstack([lum * 0.95, lum * 0.98, lum * 1.03]), 0.48, 0.96).astype(np.float32)
    arch = rng_d.integers(0, 12, size=nd, dtype=np.int32)
    data = {"pos": pos, "scales": sc, "rot0": rot0, "cols": col, "arch": arch}
    _WORLD_CACHE["cassini_div"] = data
    return data


def get_split_chunk_specks():
    if "split_specks" in _WORLD_CACHE:
        return _WORLD_CACHE["split_specks"]
    rng_sp = np.random.default_rng(102)
    ns = 90
    base_x = rng_sp.normal(0.0, 0.75, ns).astype(np.float32)
    base_y = rng_sp.normal(0.0, 1.15, ns).astype(np.float32)
    base_z = rng_sp.normal(0.0, 0.95, ns).astype(np.float32)
    sc = rng_sp.uniform(0.03, 0.09, (ns, 3)).astype(np.float32)
    is_dk = rng_sp.uniform(0, 1, (ns, 1)) < 0.08
    col = np.where(is_dk, np.array([[0.32, 0.26, 0.22]]), np.array([[0.92, 0.96, 0.99]])).astype(np.float32)
    rot0 = rng_sp.uniform(0, 6.28, (ns, 3)).astype(np.float32)
    arch = rng_sp.integers(0, 12, ns, dtype=np.int32)
    data = {"bx": base_x, "by": base_y, "bz": base_z, "scales": sc, "cols": col, "rot0": rot0, "arch": arch}
    _WORLD_CACHE["split_specks"] = data
    return data


def get_cda_dust_field():
    if "cda_dust" in _WORLD_CACHE:
        return _WORLD_CACHE["cda_dust"]
    rng_d = np.random.default_rng(20230512)
    n_loc, n_vis = 240, 80
    data = {
        "n_loc": n_loc, "n_vis": n_vis,
        "lx0": rng_d.uniform(-35, 35, n_loc).astype(np.float32),
        "ly": rng_d.uniform(-14, 14, n_loc).astype(np.float32),
        "lz": rng_d.uniform(-25, 25, n_loc).astype(np.float32),
        "vx0": rng_d.uniform(-35, 35, n_vis).astype(np.float32),
        "vy0": rng_d.uniform(-18, 18, n_vis).astype(np.float32),
        "vz": rng_d.uniform(-20, 20, n_vis).astype(np.float32),
        "scales": np.full((n_loc + n_vis, 3), 0.09, dtype=np.float32),
        "cols": np.vstack([
            np.tile(np.array([[0.78, 0.86, 0.96]], dtype=np.float32), (n_loc, 1)),
            np.tile(np.array([[1.00, 0.80, 0.45]], dtype=np.float32), (n_vis, 1)),
        ]),
        "rot0": rng_d.uniform(0, 6.28, (n_loc + n_vis, 3)).astype(np.float32),
        "arch": rng_d.integers(0, 12, n_loc + n_vis, dtype=np.int32),
    }
    _WORLD_CACHE["cda_dust"] = data
    return data


def get_vapor_field():
    if "vapor_field" in _WORLD_CACHE:
        return _WORLD_CACHE["vapor_field"]
    rng_v = np.random.default_rng(202412)
    nv = 380
    data = {
        "nv": nv,
        "vp": rng_v.uniform(0, 6.28, nv).astype(np.float32),
        "vr": rng_v.uniform(0.3, 1.0, nv).astype(np.float32),
        "vy_base": rng_v.uniform(0.5, 4.5, nv).astype(np.float32),
        "rot0": rng_v.uniform(0, 6.28, (nv, 3)).astype(np.float32),
        "arch": rng_v.integers(0, 12, nv, dtype=np.int32),
    }
    _WORLD_CACHE["vapor_field"] = data
    return data


def get_p1_seq03_pixel_field():
    if "p1_seq03_px" in _WORLD_CACHE:
        return _WORLD_CACHE["p1_seq03_px"]
    rng_px = np.random.default_rng(5178)
    n_px = 140
    px_x = rng_px.normal(0.0, 2.6, n_px).astype(np.float32)
    px_y = rng_px.normal(0.0, 0.9, n_px).astype(np.float32)
    px_z0 = (12.0 + rng_px.normal(0.0, 3.2, n_px)).astype(np.float32)
    px_r = (0.14 + 0.42 * np.power(rng_px.uniform(0, 1, n_px), 2.2)).astype(np.float32)
    px_sc = np.stack([px_r * rng_px.uniform(0.75, 1.3, n_px), px_r * rng_px.uniform(0.7, 1.2, n_px), px_r * rng_px.uniform(0.75, 1.3, n_px)], axis=1).astype(np.float32)
    px_rot0 = rng_px.uniform(0, 6.28, (n_px, 3)).astype(np.float32)
    px_om = rng_px.uniform(-0.3, 0.3, (n_px, 3)).astype(np.float32)
    px_lum = rng_px.uniform(0.68, 0.94, (n_px, 1)).astype(np.float32)
    px_col = np.clip(np.hstack([px_lum * 0.94, px_lum * 0.97, px_lum * 1.03]), 0.50, 0.96).astype(np.float32)
    px_arch = rng_px.integers(0, 12, size=n_px, dtype=np.int32)
    data = {"x": px_x, "y": px_y, "z0": px_z0, "sc": px_sc, "rot0": px_rot0, "om": px_om, "col": px_col, "arch": px_arch}
    _WORLD_CACHE["p1_seq03_px"] = data
    return data


def get_p1_seq05_star_field():
    if "p1_seq05_star" in _WORLD_CACHE:
        return _WORLD_CACHE["p1_seq05_star"]
    rng = np.random.default_rng(7711)
    pos_list, sc_list = [], []
    n1, n2, n3 = 120, 280, 520
    pos_list.append(np.stack([rng.uniform(-34, -6, n1), rng.normal(0, 2.8, n1), rng.uniform(0, 24, n1)], axis=1))
    sc_list.append(np.tile(rng.uniform(0.35, 0.85, (n1, 1)), (1, 3)))
    pos_list.append(np.stack([rng.uniform(-6, 9, n2), rng.normal(0, 2.2, n2), rng.uniform(-2, 22, n2)], axis=1))
    sc_list.append(np.tile(rng.uniform(0.55, 1.15, (n2, 1)), (1, 3)))
    pos_list.append(np.stack([rng.uniform(9, 32, n3), rng.normal(0, 1.9, n3), rng.uniform(-4, 20, n3)], axis=1))
    sc_list.append(np.tile(rng.uniform(0.85, 1.65, (n3, 1)), (1, 3)))
    pos_all = np.vstack(pos_list).astype(np.float32)
    sc_all = np.vstack(sc_list).astype(np.float32)
    n_tot = len(pos_all)
    rot0 = rng.uniform(0, 6.28, (n_tot, 3)).astype(np.float32)
    om = rng.uniform(-0.2, 0.2, (n_tot, 3)).astype(np.float32)
    lum = rng.uniform(0.66, 0.94, (n_tot, 1)).astype(np.float32)
    col_all = np.clip(np.hstack([lum * 0.94, lum * 0.97, lum * 1.03]), 0.48, 0.96).astype(np.float32)
    arch = rng.integers(0, 12, size=n_tot, dtype=np.int32)
    data = {"pos": pos_all, "sc": sc_all, "rot0": rot0, "om": om, "col": col_all, "arch": arch}
    _WORLD_CACHE["p1_seq05_star"] = data
    return data
