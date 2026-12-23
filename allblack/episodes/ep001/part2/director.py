"""
ALLBLACK EP001 — PART 2: Daphnis, Blériot, Mimas & The 2009 Equinox
Master Cinematic Director (v2.0.0 — Engine v1.0.3, Assets v1.1.0)
V2 Upgrades:
  - Zero Dead Frames Rule: continuous motivated camera drift/orbit across all 387.760s
  - Circular Sun glow (zero square bounding box)
  - Sculpted matte Daphnis equatorial ridge (no white blowout)
  - 4-chapter dynamic Blériot propeller with luminous pale disturbed-ice blades
  - Continuously orbiting 3D Mimas 2:1 orbital resonance camera
  - Organic asymmetric 9-ridge jagged Equinox B-ring mountain range
  - Continuous slow orbit on 660-ft moonlet + lateral parallax push across backlit streak finale
"""
import os
import sys
import math
import numpy as np

_HERE = os.path.dirname(os.path.abspath(__file__))
_ALLBLACK = os.path.abspath(os.path.join(_HERE, "..", "..", ".."))
if _ALLBLACK not in sys.path:
    sys.path.insert(0, _ALLBLACK)

from engine.engine import (
    FrameBuffer, Camera, AssetLibrary,
    mat4_trs, v3, norm, lerp, clamp, smoothstep, smootherstep,
)
from engine.typography import Overlay, fade_env, COL_WHITE, COL_AMBER, COL_MUTED

DURATION_SEC = 387.760
FPS = 30
SUN_DIR = norm(v3(0.76, 0.24, 0.60))
SKY_DARK = 0.30

_CACHE = {}

def _get_keeler_rocks():
    if "keeler_rocks" in _CACHE:
        return _CACHE["keeler_rocks"]
    rng = np.random.default_rng(20050509)
    N = 2600
    side = np.where(np.arange(N) < N // 2, -1.0, 1.0).astype(np.float32)
    z = rng.uniform(-175.0, 175.0, size=N).astype(np.float32)
    is_crest = rng.uniform(0.0, 1.0, size=N) < 0.48
    u_depth = np.where(
        is_crest,
        rng.normal(1.8, 2.4, size=N),
        np.power(rng.uniform(0.0, 1.0, size=N), 1.55) * 48.0,
    ).astype(np.float32)
    u_depth = np.clip(u_depth, -3.2, 50.0)
    y = np.clip(rng.normal(0.0, 0.52, size=N), -1.7, 1.7).astype(np.float32)
    rad = np.where(
        is_crest,
        0.24 + 0.92 * np.power(rng.uniform(0.0, 1.0, size=N), 2.3),
        0.38 + 1.25 * np.power(rng.uniform(0.0, 1.0, size=N), 2.6),
    ).astype(np.float32)
    scales = np.stack([
        rad * rng.uniform(0.75, 1.35, size=N),
        rad * rng.uniform(0.50, 0.95, size=N),
        rad * rng.uniform(0.75, 1.35, size=N),
    ], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 2.0 * math.pi, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.25, 0.25, size=(N, 3)).astype(np.float32)
    lum = rng.uniform(0.70, 0.97, size=(N, 1)).astype(np.float32)
    cols = np.clip(np.hstack([lum * 0.97, lum * 1.00, lum * 1.05]), 0.55, 0.99).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"side": side, "z": z, "depth": u_depth, "y": y, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _CACHE["keeler_rocks"] = data
    return data


def _get_propeller_rocks():
    if "prop_rocks" in _CACHE:
        return _CACHE["prop_rocks"]
    rng = np.random.default_rng(19090725)
    N = 2100
    x = rng.uniform(-44.0, 44.0, size=N).astype(np.float32)
    z = rng.uniform(-115.0, 115.0, size=N).astype(np.float32)
    y = np.clip(rng.normal(0.0, 0.45, size=N), -1.4, 1.4).astype(np.float32)
    in_b1 = (z > 2.0) & (z < 70.0) & (np.abs(x + 6.5) < 3.4)
    x[in_b1] += np.where(x[in_b1] + 6.5 >= 0, 3.8, -3.8)
    in_b2 = (z < -2.0) & (z > -70.0) & (np.abs(x - 6.5) < 3.4)
    x[in_b2] += np.where(x[in_b2] - 6.5 >= 0, 3.8, -3.8)

    rad = (0.20 + 0.78 * np.power(rng.uniform(0.0, 1.0, size=N), 2.4)).astype(np.float32)
    scales = np.stack([rad * 1.1, rad * 0.65, rad * 1.1], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 6.28, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.35, 0.35, size=(N, 3)).astype(np.float32)
    lum = rng.uniform(0.70, 0.97, size=(N, 1)).astype(np.float32)
    cols = np.clip(np.hstack([lum * 0.97, lum * 1.00, lum * 1.05]), 0.54, 0.99).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"x": x, "y": y, "z": z, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _CACHE["prop_rocks"] = data
    return data


def _get_equinox_peaks():
    """V2 Organic Asymmetric 9-Ridge Jagged B-Ring Mountain Range (no symmetric procedural cones!)."""
    if "eq_peaks" in _CACHE:
        return _CACHE["eq_peaks"]
    rng = np.random.default_rng(20090726)
    peak_xs = [-68.0, -49.0, -34.0, -19.5, -5.0,  3.5, 21.0, 38.0, 59.0]
    peak_hs = [ 12.5,  16.5,  14.0,  19.5, 16.0, 22.5, 18.2, 13.5, 15.0]
    peak_ws = [ 10.5,   6.8,   9.0,   7.0,  6.2,  9.8,  7.8, 10.5,  7.5]
    peak_zs = [  9.2,   6.4,   8.8,   7.1,  9.5,  7.5,  6.8,  9.0,  7.8]
    pos_l, sc_l, col_l = [], [], []
    for px, ph, pw, pz in zip(peak_xs, peak_hs, peak_ws, peak_zs):
        m = 240
        u_h = np.power(rng.uniform(0.0, 1.0, size=m), 1.38)
        yy = u_h * ph
        # Asymmetric jagged ridge lean + porous gaps for grazing sunlight!
        lean = (u_h ** 1.2) * rng.uniform(-1.8, 1.8)
        spread = (1.0 - 0.68 * u_h) * pw
        xx = px + lean + rng.normal(0.0, spread * 0.62, size=m)
        zz = pz + rng.normal(0.0, spread * 0.48, size=m)
        pos_l.append(np.stack([xx, yy, zz], axis=1))
        rad = (0.34 + 1.18 * np.power(rng.uniform(0.0, 1.0, size=m), 2.15)).astype(np.float32)
        sc_l.append(np.stack([rad * 1.12, rad * 0.85, rad * 1.12], axis=1))
        lum = rng.uniform(0.64, 0.94, size=(m, 1)).astype(np.float32)
        col_l.append(np.clip(np.hstack([lum * 1.02, lum * 0.99, lum * 0.95]), 0.44, 0.99))

    # Flat surrounding B-ring ice field in front of peaks (z in [-160..12])
    nb = 1000
    bx = rng.uniform(-85.0, 85.0, size=nb)
    bz = rng.uniform(-160.0, 12.0, size=nb)
    by = np.clip(rng.normal(0.3, 0.45, size=nb), -0.6, 1.4)
    pos_l.append(np.stack([bx, by, bz], axis=1))
    br = (0.22 + 0.68 * np.power(rng.uniform(0.0, 1.0, size=nb), 2.5)).astype(np.float32)
    sc_l.append(np.stack([br, br * 0.6, br], axis=1))
    bl = rng.uniform(0.54, 0.84, size=(nb, 1)).astype(np.float32)
    col_l.append(np.clip(np.hstack([bl * 1.0, bl * 0.96, bl * 0.90]), 0.35, 0.92))

    pos = np.vstack(pos_l).astype(np.float32)
    scales = np.vstack(sc_l).astype(np.float32)
    cols = np.vstack(col_l).astype(np.float32)
    N = len(pos)
    rot0 = rng.uniform(0.0, 6.28, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.20, 0.20, size=(N, 3)).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"pos": pos, "scales": scales, "cols": cols, "rot0": rot0, "omega": omega, "arch": arch}
    _CACHE["eq_peaks"] = data
    return data


def _draw_keeler_scene(fb, cam, t, daph_z_eff, draw_daphnis=True, thread_alpha=0.0, daph_tint=(0.86, 0.85, 0.83), sun_override=None):
    a = fb.assets
    kr = _get_keeler_rocks()
    gap_hw = 21.0
    sat_radius = 60268.0
    sat_dir = norm(v3(-0.98, -0.02, 0.14))
    sun_d = SUN_DIR if sun_override is None else sun_override

    sat_c_exact = v3(-2.2645 * sat_radius, 0.0, daph_z_eff)
    fb.render_sky_and_saturn(
        cam, sun_d, sat_center=sat_c_exact, sat_radius=sat_radius, sat_rot=1.12 + 0.003 * (269.66 + t),
        draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
        ring_r_in=1.235, ring_r_out=2.272, ring_half_thick=0.00018, ring_alpha_scale=0.88,
        keeler_detail=True, keeler_r=2.2645, keeler_half_w=21.0 / sat_radius,
        daphnis_phi=0.0, wave_amp=11.5 / sat_radius, wave_k=3600.0,
    )

    dz = kr["z"] - daph_z_eff
    side = kr["side"]
    arc_curve = -(dz * dz) / 18000.0
    env_in = np.where(dz > 0.0, np.minimum(1.0, dz / 7.0) * np.exp(-dz / 120.0), 0.0)
    ph_in = dz * 0.27
    w_in = 10.2 * env_in * (0.76 * np.sin(ph_in) + 0.24 * np.sin(2.0 * ph_in - 0.55) + 0.08 * np.cos(3.0 * ph_in)) * np.exp(-np.maximum(0.0, kr["depth"]) / 15.0)
    ad = -dz
    env_out = np.where(ad > 0.0, np.minimum(1.0, ad / 7.0) * np.exp(-ad / 120.0), 0.0)
    ph_out = ad * 0.27
    w_out = 10.2 * env_out * (0.76 * np.sin(ph_out) + 0.24 * np.sin(2.0 * ph_out - 0.55) + 0.08 * np.cos(3.0 * ph_out)) * np.exp(-np.maximum(0.0, kr["depth"]) / 15.0)
    wave_disp = np.where(side < 0, w_in, -w_out)

    x_rocks = side * (gap_hw + kr["depth"]) + wave_disp + arc_curve
    pos_kr = np.stack([x_rocks, kr["y"], kr["z"]], axis=1).astype(np.float32)
    rot_kr = (kr["rot0"] + kr["omega"] * (269.66 + t)).astype(np.float32)
    fb.render_rock_instances(cam, sun_d, sat_dir, pos_kr, rot_kr, kr["scales"], kr["cols"], kr["arch"], sat_bounce=0.56)

    if draw_daphnis:
        daph_pos = v3(0.0, 0.0, daph_z_eff)
        daph_mat = mat4_trs(daph_pos, (0.04, 0.35 + 0.08 * (19.66 + t), 0.02), (4.3, 3.3, 3.9))
        fb.render_mesh(cam, sun_d, sat_dir, a.daphnis, daph_mat,
                       tint=daph_tint, metal=0.02, rough=0.90, sat_bounce=0.32,
                       double_sided=True, ambient=0.03)

    if thread_alpha > 0.01:
        rng_th = np.random.default_rng(20170116)
        nt = 340
        u_th = np.power(rng_th.uniform(0.0, 1.0, size=nt), 1.15)
        # Subtle outward dispersion drift over time so thread feels physically alive
        disp_drift = 0.08 * max(0.0, t - 92.0)
        tz = daph_z_eff - 3.6 - u_th * (38.0 + disp_drift * 1.5)
        spread_x = 0.22 + (3.2 + disp_drift * 0.25) * (u_th ** 1.45)
        tx = rng_th.normal(0.0, spread_x, size=nt) - 0.8 * (u_th ** 1.2)
        ty = rng_th.normal(0.0, 0.18 + 0.55 * u_th, size=nt)
        tr = (0.09 + 0.20 * (1.0 - 0.55 * u_th) * rng_th.uniform(0.5, 1.2, size=nt)).astype(np.float32)
        t_pos = np.stack([tx, ty, tz], axis=1).astype(np.float32)
        t_sc = np.stack([tr, tr * 0.7, tr], axis=1).astype(np.float32)
        t_rot = (rng_th.uniform(0.0, 6.28, size=(nt, 3)) + 0.22 * t).astype(np.float32)
        fade_c = (thread_alpha * (0.88 - 0.45 * u_th))[:, None].astype(np.float32)
        t_col = np.clip(np.hstack([fade_c * 0.96, fade_c * 0.99, fade_c * 1.05]), 0.15, 0.98).astype(np.float32)
        t_arch = rng_th.integers(0, 12, size=nt, dtype=np.int32)
        fb.render_rock_instances(cam, sun_d, sat_dir, t_pos, t_rot, t_sc, t_col, t_arch, sat_bounce=0.50)


# ==============================================================================
# PART 2 V2 SEQUENCES (ZERO DEAD FRAMES — CONTINUOUS CINEMATIC MOTION)
# ==============================================================================

def _render_p2_seq01_seq02(fb, ov, t, w, h):
    a = fb.assets
    sat_dir = norm(v3(-0.98, -0.02, 0.14))
    daph_z0 = 0.32 * (269.66 - 250.44)

    if t < 8.24:
        chunk_z = daph_z0 + 5.8
        chunk_x = -12.0
    elif t < 11.36:
        ur = smootherstep(t, 8.24, 11.36)
        chunk_z = lerp(daph_z0 + 5.8, daph_z0 - 28.0, ur)
        chunk_x = lerp(-12.0, -21.0, ur)
    else:
        dt_f = t - 11.36
        chunk_z = (daph_z0 - 28.0) + dt_f * 1.48
        swing = smootherstep(t, 29.0, 44.5) * (1.0 - 0.65 * smootherstep(t, 47.0, 56.0))
        chunk_x = -21.0 + 9.2 * swing

    chunk_pos = v3(chunk_x, 0.0, chunk_z)
    p1_end_cam = v3(-16.0, 34.0, daph_z0 - 44.0)
    p1_end_look = v3(0.0, 0.0, daph_z0 + 6.0)

    if t < 8.24:
        u_push = smootherstep(t, 0.2, 8.24)
        cam_pos = lerp(p1_end_cam, chunk_pos + v3(-4.5, 2.2, -7.5), u_push)
        look = lerp(p1_end_look, chunk_pos + v3(1.5, 0.0, 2.0), u_push)
        fov = lerp(52.0, 45.0, u_push)
    elif t < 11.36:
        ur = smootherstep(t, 8.24, 11.36)
        cam_pos = chunk_pos + v3(lerp(-4.5, -5.2, ur), lerp(2.2, 1.8, ur), lerp(-7.5, -6.5, ur))
        look = lerp(chunk_pos + v3(1.5, 0.0, 2.0), v3(0.0, 0.0, daph_z0), ur)
        fov = 46.0
    elif t < 51.52:
        u_pass = smootherstep(t, 28.0, 41.5)
        cam_pos = chunk_pos + v3(-5.0 - 1.5 * u_pass, 2.0 + 1.5 * u_pass, -6.5)
        look_daph = v3(0.0, 0.0, daph_z0)
        look_ahead = chunk_pos + v3(6.5, -0.2, 8.0)
        look = lerp(look_daph, look_ahead, smootherstep(t, 36.0, 45.5))
        fov = 46.0
    else:
        u_back = smootherstep(t, 51.52, 55.20)
        u_climb = smootherstep(t, 54.0, 60.72)
        cam_pos = chunk_pos + v3(-6.5 - 3.0 * u_climb, 3.8 + 6.5 * u_climb, -4.0 + 3.0 * u_climb)
        look = lerp(chunk_pos + v3(6.5, -0.2, 8.0), v3(-12.0, -0.5, daph_z0 - 4.0), u_back)
        fov = lerp(46.0, 50.0, u_back)

    cam = Camera(cam_pos, look, fov_deg=fov)
    _draw_keeler_scene(fb, cam, t, daph_z0, draw_daphnis=True)

    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock,
                   mat4_trs(chunk_pos, (0.3 + 0.14 * t, 0.7 + 0.18 * t, 0.1), (1.35, 1.15, 1.25)),
                   tex=a.ice_tex, tint=(0.98, 1.00, 1.05), rough=0.42, sat_bounce=0.60)

    a_rw = fade_env(t, 8.24, 11.40, fi=0.25, fo=0.35)
    if a_rw > 0.01:
        ov.label("Rewinding a few hours", w * 0.5, h * 0.12, size_1080=52, weight="medium", color=COL_MUTED, alpha=a_rw)
    a_in = fade_env(t, 21.84, 27.50, fi=0.35, fo=0.45)
    if a_in > 0.01:
        ov.label("Inside lane: closer to Saturn", w * 0.5, h * 0.87, size_1080=56, weight="medium", color=COL_WHITE, alpha=a_in)


def _render_p2_seq03_seq04(fb, ov, t, w, h):
    daph_z0 = 6.1504

    if t < 92.24:
        if t < 73.84:
            u = smootherstep(t, 60.72, 73.84)
            cam_pos = v3(lerp(-24.0, -34.0, u), lerp(10.0, 44.0, u), lerp(30.0, 48.0, u))
            look = v3(-14.0, 0.0, daph_z0 + 18.0)
        elif t < 84.81:
            u = smootherstep(t, 73.84, 84.81)
            cam_pos = v3(lerp(-34.0, 32.0, u), lerp(44.0, 34.0, u), lerp(48.0, -28.0, u))
            look = v3(lerp(-14.0, 14.0, u), 0.0, lerp(daph_z0 + 18.0, daph_z0 - 24.0, u))
        else:
            # Continuous slow orbital glide through 01:32.24 (ZERO 3.6s freeze!)
            u = smootherstep(t, 84.81, 92.24)
            cam_pos = v3(lerp(32.0, -4.0, u), lerp(34.0, 58.0, u), lerp(-28.0, 62.0, u))
            look = v3(0.0, 0.0, lerp(daph_z0 - 24.0, daph_z0 + 54.0, u))
        cam = Camera(cam_pos, look, fov_deg=50.0)
        _draw_keeler_scene(fb, cam, t, daph_z0, draw_daphnis=True)

        a_dir = fade_env(t, 86.20, 91.80, fi=0.40, fo=0.40)
        if a_dir > 0.01:
            ov.line((w * 0.42, h * 0.84), (w * 0.58, h * 0.84), color=COL_AMBER, alpha=a_dir * 0.90, width_1080=3.0)
            ov.dot((w * 0.58, h * 0.84), r_1080=7.0, color=COL_AMBER, alpha=a_dir)
            ov.label("Direction of travel", w * 0.5, h * 0.90, size_1080=52, weight="medium", color=COL_WHITE, alpha=a_dir)
    else:
        # SEQ04 V2 (01:32.24-02:15.42): Continuous orbital arc from t=92.24 all the way to t=135.42 (ZERO waits or freezes!)
        if t < 104.00:
            # Immediate smooth sweeping arc moving the black Keeler Gap behind Daphnis!
            u = smootherstep(t, 92.24, 104.00)
            ang = lerp(-0.85, 0.14, u)
            rad = lerp(22.0, 21.0, u)
            cam_pos = v3(rad * math.sin(ang), lerp(14.0, 6.0, u), daph_z0 - rad * math.cos(ang))
            look = v3(0.0, 0.0, daph_z0 - 2.0 * u)
            fov = 44.0
            sun_use = SUN_DIR
            d_tint = (0.86, 0.85, 0.83)
        elif t < 122.40:
            # Follow the dispersing fine ice thread along the black gap continuously!
            u = smootherstep(t, 104.00, 122.40)
            cam_pos = v3(lerp(3.0, 7.5, u), lerp(6.0, 9.8, u), lerp(daph_z0 - 21.0, daph_z0 - 44.0, u))
            look = v3(lerp(0.0, -0.8, u), 0.0, lerp(daph_z0 - 2.0, daph_z0 - 18.0, u))
            fov = 44.0
            sun_use = SUN_DIR
            d_tint = (0.86, 0.85, 0.83)
        else:
            # 02:02.40-02:15.42: Continuous smooth orbital close-up around Daphnis's sunlit side & sculpted equatorial ridge!
            # Raking side-light + matte dusty tint eliminates V1 white blowout!
            u = smootherstep(t, 122.40, 135.42)
            ang = lerp(0.45, 2.35, u)
            rad = lerp(18.0, 12.2, smoothstep(u, 0.0, 0.45)) - 1.4 * u
            cam_pos = v3(rad * math.sin(ang), lerp(5.5, 1.8, u), daph_z0 - rad * math.cos(ang))
            look = v3(0.0, 0.15, daph_z0)
            fov = lerp(42.0, 36.0, u)
            sun_use = norm(v3(0.84, 0.28, -0.46))  # Raking sculpted sunlight across equatorial seam!
            d_tint = (0.76, 0.74, 0.71)

        cam = Camera(cam_pos, look, fov_deg=fov)
        th_a = smoothstep(t, 94.0, 102.0) * (1.0 - smoothstep(t, 121.5, 124.5))
        _draw_keeler_scene(fb, cam, t, daph_z0, draw_daphnis=True, thread_alpha=th_a, daph_tint=d_tint, sun_override=sun_use)

        a_jan = fade_env(t, 92.40, 97.80, fi=0.35, fo=0.45)
        if a_jan > 0.01:
            ov.label("January 2017", w * 0.5, h * 0.14, size_1080=62, weight="medium", color=COL_WHITE, alpha=a_jan)
        a_seam = fade_env(t, 125.50, 134.50, fi=0.40, fo=0.45)
        if a_seam > 0.01:
            ov.label("Equatorial ridge", w * 0.5, h * 0.87, size_1080=54, weight="medium", color=COL_WHITE, alpha=a_seam)


def _render_p2_seq05_seq06(fb, ov, t, w, h):
    """
    SEQ05-06 V2 (02:15.42-03:41.07): 4 distinct dynamic camera chapters across Blériot!
    Ch1 (135.42-154.80): Banking approach leaving Keeler Gap on right, spotting two pale offset blades
    Ch2 (154.80-166.50): Low fast skimming run down Blade 1's pale icy ridge
    Ch3 (166.50-186.80): Tilted low-angle sweep across offset unseen center into Blade 2
    Ch4 (186.80-221.07): Continuously orbiting elevated pull-back showing fast inner ice streaming out of frame & tips healing
    """
    pr = _get_propeller_rocks()
    sat_dir = norm(v3(-0.92, -0.05, 0.38))

    if t < 154.80:
        u = smootherstep(t, 135.42, 154.80)
        cam_pos = v3(lerp(42.0, -6.5, u), lerp(58.0, 10.5, u), lerp(95.0, 72.0, u))
        look = v3(lerp(2.0, -6.5, u), 0.0, lerp(28.0, 12.0, u))
        fov = lerp(52.0, 46.0, u)
    elif t < 166.50:
        u = smootherstep(t, 154.80, 166.50)
        cam_pos = v3(lerp(-6.5, -3.5, u), lerp(10.5, 6.5, u), lerp(72.0, 2.0, u))
        look = v3(lerp(-6.5, 4.0, u), -0.5, lerp(12.0, -28.0, u))
        fov = 46.0
    elif t < 186.80:
        u = smootherstep(t, 166.50, 186.80)
        ang = lerp(0.15, -0.85, u)
        rad = lerp(24.0, 52.0, u)
        cam_pos = v3(rad * math.sin(ang), lerp(9.5, 36.0, u), -rad * math.cos(ang))
        look = v3(lerp(4.0, 0.0, u), 0.0, lerp(-18.0, 0.0, u))
        fov = lerp(46.0, 48.0, u)
    else:
        # Ch4: Continuous slow 3D orbital yaw + climb so camera NEVER sits still while ice streams past & tips heal!
        u = (t - 186.80) / (221.07 - 186.80)
        ang = lerp(-0.85, 0.45, smootherstep(u, 0.0, 1.0))
        rad = lerp(52.0, 88.0, smootherstep(u, 0.0, 1.0))
        cam_pos = v3(rad * math.sin(ang), lerp(36.0, 74.0, smootherstep(u, 0.0, 1.0)), -rad * math.cos(ang))
        look = v3(0.0, 0.0, lerp(0.0, 8.0, u))
        fov = 48.0

    cam = Camera(cam_pos, look, fov_deg=fov)
    fb.render_sky_and_saturn(
        cam, SUN_DIR, sat_center=v3(-2800, -220, 1400), sat_radius=1200.0, sat_rot=1.22,
        draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK,
    )
    fb.render_propeller_sheet(cam, SUN_DIR, plane_y=-0.6, blade_len=66.0, blade_off_x=6.5, blade_w=4.4, drift_t=(t - 135.42) * 1.4, alpha_scale=0.90)

    # Faster, more dynamic shearing 3D water-ice chunks streaming past on inside & trailing on outside!
    dt_p = t - 135.42
    z_sh = ((pr["z"] - 0.24 * pr["x"] * dt_p + 115.0) % 230.0) - 115.0
    pos_p = np.stack([pr["x"], pr["y"], z_sh], axis=1).astype(np.float32)
    rot_p = (pr["rot0"] + pr["omega"] * t).astype(np.float32)
    fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_p, rot_p, pr["scales"], pr["cols"], pr["arch"], sat_bounce=0.52)

    a_dot = fade_env(t, 170.80, 186.00, fi=0.35, fo=0.50)
    if a_dot > 0.01:
        pc = cam.project(v3(0.0, 0.4, 0.0), w, h)
        if pc:
            ov.dot((pc[0], pc[1]), r_1080=6.5, color=COL_AMBER, alpha=a_dot)
    a_bl = fade_env(t, 175.00, 184.00, fi=0.35, fo=0.45)
    if a_bl > 0.01:
        ov.label("Blériot", w * 0.5, h * 0.85, size_1080=72, weight="medium", color=COL_WHITE, alpha=a_bl)
        ov.label("Propeller structure — A ring", w * 0.5, h * 0.915, size_1080=46, weight="regular", color=COL_MUTED, alpha=a_bl * 0.90)


def _render_p2_seq07(fb, ov, t, w, h):
    a = fb.assets
    sat_radius = 1000.0
    sat_center = v3(0.0, 0.0, 0.0)

    if t < 241.00:
        u_wide = smootherstep(t, 221.07, 231.00)
        u_div = smootherstep(t, 231.00, 241.00)
        cam_pos = v3(lerp(-900.0, 0.0, u_wide) + 95.0 * u_div, lerp(1450.0, 420.0, u_wide) - 180.0 * u_div, lerp(-2850.0, -2010.0, u_wide))
        look = v3(20.0 * u_div, 0.0, lerp(-1400.0, -1985.0, u_wide))
        cam = Camera(cam_pos, look, fov_deg=46.0)
        fb.render_sky_and_saturn(
            cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=1.30 + 0.004 * t,
            draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
            ring_half_thick=0.0018, ring_alpha_scale=0.95,
        )

        a_cd = fade_env(t, 231.50, 240.40, fi=0.40, fo=0.45)
        if a_cd > 0.01:
            p_b = cam.project(v3(0.0, 0.0, -1950.0), w, h)
            p_a = cam.project(v3(0.0, 0.0, -2026.0), w, h)
            if p_b and p_a:
                ov.measure_span((p_b[0], p_b[1]), (p_a[0], p_a[1]), "Cassini Division: ~3,000 miles",
                                alpha=a_cd, color=COL_AMBER, offset_y_1080=-60, progress=smoothstep(t, 231.50, 232.80))

        a_merc = fade_env(t, 236.20, 240.80, fi=0.45, fo=0.45)
        if a_merc > 0.01 and a.sphere_uv is not None and a.mercury_tex is not None:
            merc_pos = v3(0.0, 12.0, -1988.0)
            merc_r = 38.0 * (0.85 + 0.15 * a_merc)
            fb.render_mesh(cam, SUN_DIR, v3(0, 1, 0), a.sphere_uv,
                           mat4_trs(merc_pos, (0.0, 0.8 + 0.30 * (t - 236.0), 0.0), merc_r),
                           tex=a.mercury_tex, tint=(0.94 * a_merc, 0.93 * a_merc, 0.91 * a_merc),
                           metal=0.02, rough=0.88, sat_bounce=0.15, ambient=0.06)
            ov.label("Mercury: 3,032 miles (scale reference)", w * 0.5, h * 0.87, size_1080=52, weight="medium", color=COL_WHITE, alpha=a_merc)
    else:
        u_in = smootherstep(t, 241.00, 254.48)
        cam_pos = v3(lerp(-18.0, 18.0, u_in), lerp(18.0, 7.5, u_in), lerp(-2024.0, -1942.0, u_in))
        look = v3(lerp(-8.0, 10.0, u_in), -2.0, lerp(-1980.0, -1900.0, u_in))
        cam = Camera(cam_pos, look, fov_deg=48.0)
        fb.render_sky_and_saturn(
            cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=1.34,
            draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
            ring_half_thick=0.0014, ring_alpha_scale=0.92,
        )
        rng_d = np.random.default_rng(202607)
        nd = 950
        rib = rng_d.integers(0, 3, size=nd)
        dz_pos = np.where(rib == 0, rng_d.normal(-2006.0, 2.2, nd),
                 np.where(rib == 1, rng_d.normal(-1982.0, 2.0, nd),
                          rng_d.uniform(-1975.0, -1952.0, nd))).astype(np.float32)
        dx_pos = rng_d.uniform(-90.0, 90.0, nd).astype(np.float32)
        dy_pos = rng_d.normal(0.0, 0.8, nd).astype(np.float32)
        dr = (0.20 + 0.55 * np.power(rng_d.uniform(0, 1, nd), 2.5)).astype(np.float32)
        pos_d = np.stack([dx_pos, dy_pos, dz_pos], axis=1).astype(np.float32)
        sc_d = np.stack([dr, dr * 0.65, dr], axis=1).astype(np.float32)
        rot_d = (rng_d.uniform(0, 6.28, (nd, 3)) + 0.18 * t).astype(np.float32)
        lum = rng_d.uniform(0.66, 0.92, (nd, 1)).astype(np.float32)
        col_d = np.clip(np.hstack([lum * 0.96, lum * 0.99, lum * 1.04]), 0.50, 0.98).astype(np.float32)
        arch_d = rng_d.integers(0, 12, size=nd, dtype=np.int32)
        fb.render_rock_instances(cam, SUN_DIR, v3(0, 0, 1), pos_d, rot_d, sc_d, col_d, arch_d, sat_bounce=0.45)


def _render_p2_seq08(fb, ov, t, w, h):
    """SEQ08 V2 (04:14.48-04:58.88): Continuous B-ring edge glide -> Mimas orbit -> Continuously orbiting 3D 2:1 resonance!"""
    a = fb.assets
    sat_radius = 1000.0
    sat_center = v3(0.0, 0.0, 0.0)
    r_b = 1950.0
    r_mimas = 3080.0

    if t < 268.80:
        mimas_pos = v3(0.0, 0.0, -r_mimas)
        if t < 258.50:
            # Continuous fast glide along the razor-sharp B-ring edge (ZERO 3.6s freeze!)
            u_e = (t - 254.48) / (258.50 - 254.48)
            cam_pos = v3(lerp(-240.0, -110.0, u_e), lerp(65.0, 88.0, u_e), -1950.0 - 20.0 * u_e)
            look = v3(lerp(180.0, 290.0, u_e), 0.0, -1950.0)
        elif t < 264.64:
            u_pan = smootherstep(t, 258.50, 264.64)
            cam_pos = lerp(v3(-110.0, 88.0, -1970.0), v3(-35.0, 38.0, -r_mimas + 255.0), u_pan)
            look = lerp(v3(290.0, 0.0, -1950.0), mimas_pos, u_pan)
        else:
            # Continuous slow orbital arc around Mimas showcasing Herschel Crater!
            u_m = (t - 264.64) / (268.80 - 264.64)
            ang = lerp(-0.14, 0.22, u_m)
            rad = lerp(255.0, 225.0, u_m)
            cam_pos = mimas_pos + v3(rad * math.sin(ang), lerp(38.0, 22.0, u_m), rad * math.cos(ang))
            look = mimas_pos
        cam = Camera(cam_pos, look, fov_deg=44.0)
        fb.render_sky_and_saturn(
            cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=1.38 + 0.006 * t,
            draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
            ring_half_thick=0.0018, ring_alpha_scale=0.95,
        )
        if a.sphere_uv is not None and a.mimas_tex is not None:
            fb.render_mesh(cam, SUN_DIR, v3(0, 0, 1), a.sphere_uv,
                           mat4_trs(mimas_pos, (0.08, 1.35 + 0.08 * (t - 264.0), 0.0), 68.0),
                           tex=a.mimas_tex, tint=(0.94, 0.94, 0.93), metal=0.02, rough=0.88, sat_bounce=0.18, ambient=0.05)
        a_mim = fade_env(t, 264.64, 268.60, fi=0.35, fo=0.35)
        if a_mim > 0.01:
            ov.label("Mimas", w * 0.5, h * 0.85, size_1080=72, weight="medium", color=COL_WHITE, alpha=a_mim)
    else:
        # 04:28.80-04:58.88: Continuously orbiting, gently tilting 3D orbital camera (ZERO 27s rigid lock!)
        dt_r = t - 268.80
        u_rise = smootherstep(t, 268.80, 271.50)
        if t < 276.35:
            theta_ice = smootherstep(t, 271.50, 276.35) * 2.0 * math.pi
        elif t < 277.30:
            theta_ice = 2.0 * math.pi
        elif t < 282.20:
            theta_ice = (1.0 + smootherstep(t, 277.30, 282.20)) * 2.0 * math.pi
        else:
            theta_ice = 4.0 * math.pi + (t - 282.20) * 0.52
        theta_mimas = 0.5 * theta_ice

        # Smooth continuous 3D camera orbit & gentle elevation breathing around Saturn!
        cam_az = 0.042 * dt_r
        cam_dist = lerp(4200.0, 5200.0, u_rise) - 420.0 * smoothstep(t, 282.0, 298.88)
        cam_y = lerp(2600.0, 5600.0, u_rise) - 950.0 * smoothstep(t, 282.0, 298.88)
        cam_pos = v3(cam_dist * math.sin(cam_az), cam_y, -cam_dist * math.cos(cam_az))
        cam = Camera(cam_pos, v3(0.0, 0.0, 0.0), fov_deg=48.0)

        fb.render_sky_and_saturn(
            cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=1.42 + 0.03 * dt_r,
            draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
            ring_half_thick=0.0022, ring_alpha_scale=0.95,
        )

        m_pos = v3(r_mimas * math.sin(theta_mimas), 0.0, -r_mimas * math.cos(theta_mimas))
        if a.sphere_uv is not None and a.mimas_tex is not None:
            fb.render_mesh(cam, SUN_DIR, norm(sat_center - m_pos), a.sphere_uv,
                           mat4_trs(m_pos, (0.08, 1.35 + theta_mimas, 0.0), 155.0),
                           tex=a.mimas_tex, tint=(0.98, 0.97, 0.95), metal=0.02, rough=0.86, sat_bounce=0.22, ambient=0.08)

        pts_m = []
        for k in range(73):
            ang = (k / 72.0) * 2.0 * math.pi
            pp = cam.project(v3(r_mimas * math.sin(ang), 0.0, -r_mimas * math.cos(ang)), w, h)
            if pp:
                pts_m.append((pp[0], pp[1]))
        for k in range(len(pts_m) - 1):
            ov.line(pts_m[k], pts_m[k+1], color=COL_MUTED, alpha=0.28 * u_rise, width_1080=1.6)

        ice_pos = v3(r_b * math.sin(theta_ice), 0.0, -r_b * math.cos(theta_ice))
        p_ice = cam.project(ice_pos, w, h)
        p_mim = cam.project(m_pos, w, h)
        if p_ice:
            ov.dot((p_ice[0], p_ice[1]), r_1080=9.5, color=COL_AMBER, alpha=0.95)
        if p_mim:
            ov.dot((p_mim[0], p_mim[1]), r_1080=7.5, color=COL_WHITE, alpha=0.90)
        align = clamp((math.cos(theta_ice - theta_mimas) - 0.92) / 0.08, 0.0, 1.0)
        if align > 0.05 and p_ice and p_mim:
            ov.line((p_ice[0], p_ice[1]), (p_mim[0], p_mim[1]), color=COL_AMBER, alpha=align * 0.88, width_1080=3.0)

        a_half = fade_env(t, 275.80, 278.50, fi=0.25, fo=0.35)
        if a_half > 0.01:
            ov.label("1 lap — Mimas halfway", w * 0.5, h * 0.87, size_1080=58, weight="medium", color=COL_WHITE, alpha=a_half)
        a_res = fade_env(t, 281.20, 298.40, fi=0.40, fo=0.50)
        if a_res > 0.01:
            ov.label("2:1 orbital resonance", w * 0.5, h * 0.87, size_1080=68, weight="medium", color=COL_WHITE, alpha=a_res)


def _render_p2_seq09(fb, ov, t, w, h):
    """SEQ09 V2 (04:58.88-05:52.64): Immediate sweeping equinox descent -> Organic 9-ridge peaks -> Crane climb -> Canyon flythrough!"""
    a = fb.assets
    ep = _get_equinox_peaks()
    eq_sun = norm(v3(0.06, 0.055, 0.996))

    if t < 314.88:
        # 04:58.88-05:14.88: Immediate dramatic sweeping descent into the miles-long shadows (ZERO 16s freeze!)
        u = smootherstep(t, 298.88, 314.88)
        cam_pos = v3(lerp(-38.0, -8.0, u), lerp(44.0, 18.0, u), lerp(-185.0, -135.0, u))
        look = v3(lerp(-8.0, 0.0, u), lerp(2.0, 5.0, u), 8.0)
        fov = 46.0
    elif t < 329.60:
        # 05:14.88-05:29.60: Relentless low flight along the dark shadow toward the breaking peaks ("We're still going.")
        u = smootherstep(t, 314.88, 329.60)
        cam_pos = v3(lerp(-8.0, -6.5, u), lerp(18.0, 12.5, u), lerp(-135.0, -44.0, u))
        look = v3(lerp(0.0, 2.0, u), lerp(5.0, 10.5, u), 8.0)
        fov = 46.0
    elif t < 343.67:
        # 05:29.60-05:43.67: Continuous vertical crane climb + subtle lateral arc during 1.5-mile & >250 house comparison!
        u = smootherstep(t, 329.60, 343.67)
        cam_pos = v3(lerp(-6.5, -12.0, u), lerp(12.5, 19.5, u), lerp(-44.0, -32.0, u))
        look = v3(lerp(2.0, -8.0, u), lerp(10.5, 11.5, u), 8.0)
        fov = 46.0
    else:
        # 05:43.67-05:52.64: Continuous canyon fly-through between Peak (-19.5) and Peak (-5.0) with daylight pouring through!
        u = smootherstep(t, 343.67, 352.64)
        cam_pos = v3(-12.0, lerp(14.5, 6.2, u), lerp(-32.0, 22.0, u))
        look = v3(-11.5, 6.8, cam_pos[2] + 32.0)
        fov = 50.0

    cam = Camera(cam_pos, look, fov_deg=fov)
    fb.render_sky_and_saturn(cam, eq_sun, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK)
    fb.render_equinox_ring(cam, plane_y=0.0, mode=0, sun_angle_scale=1.0, shadow_len=210.0, dark_factor=1.0)
    rot_e = (ep["rot0"] + ep["omega"] * (t - 298.88)).astype(np.float32)
    fb.render_rock_instances(cam, eq_sun, v3(0, 1, 0), ep["pos"], rot_e, ep["scales"], ep["cols"], ep["arch"], sat_bounce=0.35)
    # Circular grazing Sun glow (v1.0.3 fix — zero square box!)
    fb.render_occulted_star(cam, eq_sun, color=(1.0, 0.93, 0.80), intensity=5.2, radius_px=10.5)

    a_jul = fade_env(t, 303.20, 308.60, fi=0.35, fo=0.45)
    if a_jul > 0.01:
        ov.label("July 2009 — Saturn equinox", w * 0.5, h * 0.14, size_1080=62, weight="medium", color=COL_WHITE, alpha=a_jul)

    a_15 = fade_env(t, 329.80, 343.20, fi=0.40, fo=0.45)
    if a_15 > 0.01:
        pt = cam.project(v3(3.5, 22.5, 7.5), w, h)
        pb = cam.project(v3(3.5, 0.0, 7.5), w, h)
        if pt and pb:
            gx = w * 0.62
            ov.vertical_measure(gx, pt[1], pb[1], "Peak height: ~1.5 miles", subtext="", alpha=a_15, color=COL_AMBER, side=1)

    house_u = fade_env(t, 333.20, 343.20, fi=0.50, fo=0.50)
    if house_u > 0.01:
        div_x = int(round(w * 0.30))
        ov.line((div_x, h * 0.15), (div_x, h * 0.85), color=COL_AMBER, alpha=house_u * 0.45, width_1080=1.8)
        fb.hdr[:, :div_x, :] *= (1.0 - 0.72 * house_u)
        fb.zbuf[:, :div_x] = 1e20
        h_world = cam.pos + cam.fwd * 38.0 - cam.right * 16.5 - cam.up * 2.0
        fb.render_mesh(cam, norm(v3(-0.55, 0.58, -0.60)), v3(0, 1, 0), a.bim_house,
                       mat4_trs(h_world, (0.0, 0.45 + 0.18 * (t - 333.0), 0.0), 4.8),
                       tint=(0.56 * house_u, 0.64 * house_u, 0.74 * house_u),
                       metal=0.05, rough=0.78, sat_bounce=0.14, double_sided=True, ambient=0.10)
        ov.label("30-ft house", div_x * 0.5, h * 0.24, size_1080=46, weight="regular", color=COL_MUTED, alpha=house_u)
        ov.label(">250 stacked", div_x * 0.5, h * 0.78, size_1080=52, weight="medium", color=COL_WHITE, alpha=house_u)


def _render_p2_seq10(fb, ov, t, w, h):
    """SEQ10 V2 (05:52.64-06:27.76): 25-mile needle shadow -> Continuous orbit on 660-ft moonlet -> Smooth glide & descent -> Lateral parallax push across backlit streak!"""
    a = fb.assets
    eq_sun = norm(v3(0.0, 0.045, 0.999))

    if t < 374.00:
        if t < 365.00:
            u_tr = smootherstep(t, 352.64, 365.00)
            cam_pos = v3(lerp(18.0, 8.5, u_tr), lerp(28.0, 6.2, u_tr), lerp(-50.0, 102.0, u_tr))
            look = v3(0.0, 0.8, lerp(30.0, 120.0, u_tr))
        else:
            # 06:05.00-06:14.00: Continuous slow cinematic orbit around the 660-ft embedded moonlet (ZERO 8.4s freeze!)
            u_orb = (t - 365.00) / (374.00 - 365.00)
            ang = lerp(0.44, -0.52, smootherstep(u_orb, 0.0, 1.0))
            rad = lerp(20.0, 15.5, u_orb)
            cam_pos = v3(rad * math.sin(ang), lerp(6.2, 4.4, u_orb), 120.0 - rad * math.cos(ang))
            look = v3(0.0, 1.1, 120.0)
        cam = Camera(cam_pos, look, fov_deg=44.0)
        fb.render_sky_and_saturn(cam, eq_sun, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK)
        fb.render_equinox_ring(cam, plane_y=0.0, mode=1, sun_angle_scale=1.0, shadow_len=210.0, dark_factor=1.0)
        fb.render_mesh(cam, eq_sun, v3(0, 1, 0), a.hero_rock,
                       mat4_trs(v3(0.0, 1.2, 120.0), (0.3 + 0.08 * (t - 352.0), 0.9 + 0.10 * (t - 352.0), 0.2), (1.75, 2.35, 1.65)),
                       tex=a.ice_tex, tint=(0.94, 0.92, 0.90), rough=0.65, sat_bounce=0.25)

        a_25 = fade_env(t, 360.20, 364.20, fi=0.35, fo=0.40)
        if a_25 > 0.01:
            ov.label("Shadow length: 25 miles", w * 0.5, h * 0.86, size_1080=62, weight="medium", color=COL_WHITE, alpha=a_25)
        a_660 = fade_env(t, 364.80, 369.50, fi=0.35, fo=0.45)
        if a_660 > 0.01:
            pm = cam.project(v3(0.0, 3.6, 120.0), w, h)
            if pm:
                ov.dot((pm[0], pm[1]), r_1080=6.5, color=COL_AMBER, alpha=a_660)
                ov.label("Moonlet: ~660 ft above ice", w * 0.5, h * 0.16, size_1080=58, weight="medium", color=COL_WHITE, alpha=a_660)
    else:
        # 06:14.00-06:27.76: Continuous gliding move along ring -> smooth descent -> slow lateral parallax push across backlit streak!
        u_pre = smootherstep(t, 374.00, 378.08)
        u_desc = smootherstep(t, 378.08, 382.60)
        u_push = smootherstep(t, 382.60, 387.76)
        u_streak = smootherstep(t, 383.00, 386.60)

        cam_x = lerp(-10.0, -3.5, u_pre) + lerp(0.0, 3.5, u_desc) + lerp(0.0, 6.2, u_push)
        cam_y = lerp(13.5, 11.0, u_pre) + lerp(0.0, -8.8, u_desc) + lerp(0.0, 0.35, u_push)
        cam_z = lerp(-12.0, -2.0, u_pre) + lerp(0.0, 2.0, u_desc) + lerp(0.0, 5.5, u_push)
        cam_pos = v3(cam_x, cam_y, cam_z)
        look = v3(lerp(-2.0, 0.0, u_desc) + 2.0 * u_push, lerp(3.2, 4.4, u_desc), 120.0)
        cam = Camera(cam_pos, look, fov_deg=46.0)

        fb.render_sky_and_saturn(cam, eq_sun, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK * lerp(1.0, 0.65, u_desc))
        dark_f = lerp(0.85, 0.11, u_desc)
        fb.render_equinox_ring(cam, plane_y=0.0, mode=2, sun_angle_scale=1.0, shadow_len=120.0, dark_factor=dark_f)

        fb.render_mesh(cam, eq_sun, v3(0, 1, 0), a.hero_rock_fridge,
                       mat4_trs(v3(0.0, 0.4, 24.0), (0.1, 0.6, 0.0), (5.8, 3.1, 2.8)),
                       tex=a.ice_tex, tint=(0.35, 0.38, 0.42), rough=0.55, sat_bounce=0.10, ambient=0.02)
        fb.render_mesh(cam, eq_sun, v3(0, 1, 0), a.hero_rock,
                       mat4_trs(v3(-8.5, 0.3, 28.0), (0.3, 1.2, 0.1), (4.2, 2.2, 2.4)),
                       tex=a.ice_tex, tint=(0.32, 0.35, 0.39), rough=0.55, sat_bounce=0.10, ambient=0.02)
        fb.render_mesh(cam, eq_sun, v3(0, 1, 0), a.hero_rock_right,
                       mat4_trs(v3(9.2, 0.2, 27.0), (0.4, 0.3, 0.2), (4.5, 2.3, 2.5)),
                       tex=a.ice_tex, tint=(0.32, 0.35, 0.39), rough=0.55, sat_bounce=0.10, ambient=0.02)

        # Circular Sun glow (v1.0.3 fix!) + luminous forward-scattered bright streak!
        fb.render_occulted_star(cam, eq_sun, color=(1.0, 0.92, 0.78), intensity=5.2, radius_px=9.5)
        fb.render_backlit_streak(cam, streak_y=6.8, streak_z=115.0, streak_len=46.0, intensity=0.15 + 1.18 * u_streak)


def render_frame(t_sec, width=1920, height=None):
    if height is None:
        height = width * 9 // 16
    t = clamp(float(t_sec), 0.0, DURATION_SEC)
    fb = FrameBuffer(width, height)
    ov = Overlay(width, height)

    if t < 60.72:
        _render_p2_seq01_seq02(fb, ov, t, width, height)
    elif t < 135.42:
        _render_p2_seq03_seq04(fb, ov, t, width, height)
    elif t < 221.07:
        _render_p2_seq05_seq06(fb, ov, t, width, height)
    elif t < 254.48:
        _render_p2_seq07(fb, ov, t, width, height)
    elif t < 298.88:
        _render_p2_seq08(fb, ov, t, width, height)
    elif t < 352.64:
        _render_p2_seq09(fb, ov, t, width, height)
    else:
        _render_p2_seq10(fb, ov, t, width, height)

    rgb = fb.finalize(exposure=1.06, bloom_strength=0.15, vignette=0.20)
    rgb = ov.composite(rgb)
    return rgb
