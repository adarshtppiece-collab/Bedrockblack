"""
ALLBLACK EP001 — PART 1: What Would You See Inside Saturn's Rings?
Master Cinematic Director (v2.0.0 — Engine v1.0.1)
"""
import os
import sys
import math
import numpy as np
import cv2

_HERE = os.path.dirname(os.path.abspath(__file__))
_ALLBLACK = os.path.abspath(os.path.join(_HERE, "..", "..", ".."))
if _ALLBLACK not in sys.path:
    sys.path.insert(0, _ALLBLACK)

from engine.engine import (
    FrameBuffer, Camera, AssetLibrary,
    mat4_trs, v3, norm, lerp, clamp, smoothstep, smootherstep,
)
from engine.typography import Overlay, fade_env, COL_WHITE, COL_AMBER, COL_MUTED

DURATION_SEC = 269.660
FPS = 30
SUN_DIR = norm(v3(0.76, 0.24, 0.60))
SKY_DARK = 0.30

_CACHE = {}

def _get_ring_field():
    if "ring_field" in _CACHE:
        return _CACHE["ring_field"]
    rng = np.random.default_rng(20050501)
    N = 1900
    x = rng.uniform(-78.0, 78.0, size=N).astype(np.float32)
    z = rng.uniform(-90.0, 155.0, size=N).astype(np.float32)
    y = np.clip(rng.normal(0.0, 1.85, size=N), -4.5, 4.5).astype(np.float32)
    u = rng.uniform(0.0, 1.0, size=N)
    rad = (0.14 + 0.96 * np.power(u, 3.1)).astype(np.float32)

    near_cam = (np.abs(x) < 2.2) & (np.abs(z) < 4.5) & (np.abs(y) < 1.6)
    x[near_cam] += np.where(x[near_cam] >= 0, 5.5, -5.5)
    near_l = (np.abs(x + 4.8) < 2.4) & (np.abs(z - 7.5) < 3.5)
    x[near_l] -= 4.0
    near_r = (np.abs(x - 4.4) < 2.2) & (np.abs(z - 10.5) < 3.5)
    x[near_r] += 4.0

    sx = rad * rng.uniform(0.72, 1.32, size=N)
    sy = rad * rng.uniform(0.68, 1.25, size=N)
    sz = rad * rng.uniform(0.72, 1.32, size=N)
    scales = np.stack([sx, sy, sz], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 2.0 * math.pi, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.32, 0.32, size=(N, 3)).astype(np.float32)

    base_lum = rng.uniform(0.68, 0.96, size=(N, 1)).astype(np.float32)
    cool = rng.uniform(-0.02, 0.06, size=(N, 1)).astype(np.float32)
    cols = np.clip(np.hstack([base_lum - 0.35 * cool, base_lum + 0.15 * cool, base_lum + 0.85 * cool]), 0.48, 0.99).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"x": x, "y": y, "z": z, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _CACHE["ring_field"] = data
    return data


def _get_mid_bridge_field():
    if "mid_bridge" in _CACHE:
        return _CACHE["mid_bridge"]
    rng = np.random.default_rng(314159)
    N = 1400
    x = rng.uniform(-420.0, 420.0, size=N).astype(np.float32)
    z = rng.uniform(-140.0, 620.0, size=N).astype(np.float32)
    y = np.clip(rng.normal(0.0, 1.5, size=N), -4.2, 4.2).astype(np.float32)
    u = rng.uniform(0.0, 1.0, size=N)
    rad = (0.65 + 2.10 * np.power(u, 2.8)).astype(np.float32)
    scales = np.stack([rad * 1.1, rad * 0.75, rad * 1.1], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 6.28, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.2, 0.2, size=(N, 3)).astype(np.float32)
    lum = rng.uniform(0.66, 0.94, size=(N, 1)).astype(np.float32)
    cols = np.clip(np.hstack([lum * 0.97, lum * 0.99, lum * 1.04]), 0.50, 0.99).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"x": x, "y": y, "z": z, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _CACHE["mid_bridge"] = data
    return data


def _get_wake_field():
    if "wake_field" in _CACHE:
        return _CACHE["wake_field"]
    rng = np.random.default_rng(19950812)
    N_BG = 2050
    N_CORE = 240
    N = N_BG + N_CORE

    ang = math.radians(22.0)
    ca, sa = math.cos(ang), math.sin(ang)
    lane_spacing = 14.0
    lane_id = rng.integers(-7, 8, size=N_BG)
    is_lane = rng.uniform(0.0, 1.0, size=N_BG) < 0.87
    u_perp = np.where(
        is_lane,
        lane_id * lane_spacing + rng.normal(0.0, 2.10, size=N_BG),
        rng.uniform(-105.0, 105.0, size=N_BG),
    )
    v_along = rng.uniform(-125.0, 125.0, size=N_BG)
    v_along += 2.2 * np.sin(v_along * 0.12 + lane_id * 1.7)
    x_bg = (u_perp * ca - v_along * sa).astype(np.float32)
    z_bg = (u_perp * sa + v_along * ca).astype(np.float32)
    y_bg = np.clip(rng.normal(0.0, 1.20, size=N_BG), -3.2, 3.2).astype(np.float32)

    x_c = rng.normal(0.0, 6.0, size=N_CORE).astype(np.float32)
    z_c = rng.normal(0.0, 7.2, size=N_CORE).astype(np.float32)
    y_c = np.clip(rng.normal(0.0, 1.05, size=N_CORE), -2.5, 2.5).astype(np.float32)

    x = np.concatenate([x_bg, x_c])
    y = np.concatenate([y_bg, y_c])
    z = np.concatenate([z_bg, z_c])

    u = rng.uniform(0.0, 1.0, size=N)
    rad = (0.28 + 1.05 * np.power(u, 2.8)).astype(np.float32)
    scales = np.stack([
        rad * rng.uniform(0.75, 1.30, size=N),
        rad * rng.uniform(0.70, 1.20, size=N),
        rad * rng.uniform(0.75, 1.30, size=N),
    ], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 2.0 * math.pi, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.4, 0.4, size=(N, 3)).astype(np.float32)

    base_lum = rng.uniform(0.66, 0.94, size=(N, 1)).astype(np.float32)
    cols = np.clip(np.hstack([base_lum * 0.97, base_lum * 1.00, base_lum * 1.05]), 0.48, 0.99).astype(np.float32)
    cols[N_BG:, 0] = np.clip(cols[N_BG:, 0] * 1.10, 0.64, 1.00)
    cols[N_BG:, 1] = np.clip(cols[N_BG:, 1] * 1.08, 0.64, 1.00)
    cols[N_BG:, 2] = np.clip(cols[N_BG:, 2] * 1.04, 0.62, 1.00)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {
        "x": x, "y": y, "z": z, "scales": scales, "rot0": rot0, "omega": omega,
        "cols": cols, "arch": arch, "n_bg": N_BG, "n_core": N_CORE,
    }
    _CACHE["wake_field"] = data
    return data


def _get_keeler_edge_rocks():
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
    data = {
        "side": side, "z": z, "depth": u_depth, "y": y, "is_crest": is_crest,
        "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch,
    }
    _CACHE["keeler_rocks"] = data
    return data


def _hero_chunks_state(t):
    shear_boost = smoothstep(t, 9.02, 13.50) * (1.0 - smoothstep(t, 13.95, 15.20))
    live_t = min(t, 40.0)
    lz = 5.4 + 0.56 * live_t + 11.5 * shear_boost
    lx = -4.65 - 0.15 * shear_boost
    ly = -0.35 + 0.08 * math.sin(t * 0.22)
    l_rot = (0.35 + 0.18 * t, 0.70 + 0.24 * t, 0.15 + 0.10 * t)

    rz = 12.6 - 0.52 * live_t - 9.5 * shear_boost
    if t > 14.0:
        rz = 7.2 - 0.36 * (live_t - 14.0)
    rx = 4.45 + 0.15 * shear_boost
    ry = -0.22 + 0.06 * math.cos(t * 0.27)
    r_rot = (0.85 - 0.25 * t, 1.40 + 0.31 * t, 0.40 - 0.16 * t)

    fz = 12.2 + 0.12 * min(t, 39.5)
    fx = -4.65
    fy = -0.35
    f_rot = (0.08 + 0.05 * t, 0.42 + 0.07 * t, -0.10 + 0.03 * t)

    return (
        v3(lx, ly, lz), l_rot,
        v3(rx, ry, rz), r_rot,
        v3(fx, fy, fz), f_rot,
        shear_boost,
    )


def _draw_local_ring_instances(fb, cam, t, sat_dir, shear_rate=0.055, time_offset=0.0, y_scale=1.0, z_shift=0.0):
    rf = _get_ring_field()
    tt = t + time_offset
    dz = -shear_rate * rf["x"] * tt
    z_mod = ((rf["z"] + dz + z_shift + 90.0) % 245.0) - 90.0
    pos = np.stack([rf["x"], rf["y"] * y_scale, z_mod], axis=1).astype(np.float32)
    rot = (rf["rot0"] + rf["omega"] * tt).astype(np.float32)
    fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos, rot, rf["scales"], rf["cols"], rf["arch"], sat_bounce=0.55)


def _draw_mid_bridge(fb, cam, t, sat_dir, z_offset=0.0, y_offset=0.0, scale_mult=1.0):
    mb = _get_mid_bridge_field()
    z_mod = ((mb["z"] - 0.015 * mb["x"] * t + 140.0) % 760.0) - 140.0 + z_offset
    pos = np.stack([mb["x"], mb["y"] + y_offset, z_mod], axis=1).astype(np.float32)
    rot = (mb["rot0"] + mb["omega"] * t).astype(np.float32)
    fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos, rot, mb["scales"] * scale_mult, mb["cols"], mb["arch"], sat_bounce=0.50)


def _render_seq01_seq02(fb, ov, t, w, h):
    a = fb.assets
    l_pos, l_rot, r_pos, r_rot, f_pos, f_rot, shear_boost = _hero_chunks_state(t)

    sat_radius = 1280.0
    sat_center = v3(-1180.0, -340.0, 3250.0)
    sat_dir = norm(sat_center)

    if t < 13.92:
        pan_l = smoothstep(t, 0.0, 2.2) * (1.0 - smoothstep(t, 2.6, 4.2))
        pan_r = smoothstep(t, 3.0, 4.6) * (1.0 - smoothstep(t, 5.8, 7.2))
        pull = smoothstep(t, 8.8, 12.8)
        cam_pos = v3(0.0 - 0.5 * pan_l + 0.6 * pan_r, 0.25 + 1.4 * pull, -1.8 - 4.2 * pull)
        look_x = -0.95 - 1.8 * pan_l + 2.4 * pan_r
        look_y = 0.05 - 0.15 * pull
        look_z = 11.5
        fov = 48.0 + 6.0 * pull
    elif t < 27.30:
        u1 = smootherstep(t, 13.92, 20.50)
        u2 = smootherstep(t, 21.60, 26.80)
        cam_pos = v3(lerp(0.0, -1.9, u1) - 0.30 * u2, lerp(0.25, -0.35, u1) - 0.10 * u2, lerp(-1.8, 4.4, u1) + 1.4 * u2)
        look_target = f_pos + v3(-0.20, 0.85 - 0.35 * u2, 0.0)
        look_x, look_y, look_z = float(look_target[0]), float(look_target[1]), float(look_target[2])
        fov = 47.0 - 3.0 * u2
    else:
        rise = smootherstep(t, 27.30, 30.20)
        look_down = smootherstep(t, 30.80, 35.80)
        glide = smootherstep(t, 35.50, 39.52)
        cam_pos = v3(
            lerp(-2.45, 2.2, rise) + 2.5 * look_down,
            lerp(0.70, 12.8, rise) + 4.5 * look_down + 3.0 * glide,
            lerp(9.0, -4.5, rise) - 4.0 * look_down,
        )
        sat_look = v3(-6.0, 6.2, 26.0)
        chunks_mid = 0.5 * (l_pos + r_pos) + v3(-2.5, 2.2, 4.0)
        lt = lerp(f_pos + v3(-0.35, 0.50, 0.0), sat_look, rise)
        lt = lerp(lt, chunks_mid, look_down * 0.78)
        look_x, look_y, look_z = float(lt[0]), float(lt[1]), float(lt[2])
        fov = lerp(44.0, 54.0, rise)

    cam = Camera(cam_pos, v3(look_x, look_y, look_z), fov_deg=fov)

    fb.render_sky_and_saturn(
        cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=0.45 + 0.004 * t,
        draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
        ring_half_thick=0.0012, ring_alpha_scale=0.88,
    )

    if t > 25.0:
        _draw_mid_bridge(fb, cam, t, sat_dir, z_offset=120.0, y_offset=-3.0, scale_mult=1.0)
    _draw_local_ring_instances(fb, cam, t, sat_dir, shear_rate=0.055 + 0.22 * shear_boost)

    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock,
                   mat4_trs(l_pos, l_rot, (1.75, 1.45, 1.60)),
                   tex=a.ice_tex, tint=(0.98, 1.00, 1.04), rough=0.44, sat_bounce=0.58)
    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock_right,
                   mat4_trs(r_pos, r_rot, (1.15, 1.05, 1.10)),
                   tex=a.ice_tex, tint=(0.94, 0.98, 1.04), rough=0.48, sat_bounce=0.52)
    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock_fridge,
                   mat4_trs(f_pos, f_rot, (3.25, 3.85, 2.75)),
                   tex=a.ice_tex, tint=(0.96, 0.99, 1.04), rough=0.45, sat_bounce=0.62)

    a_span = fade_env(t, 6.75, 13.85, fi=0.35, fo=0.40)
    if a_span > 0.01:
        pl = cam.project(l_pos + v3(0, 1.6, 0), w, h)
        pr = cam.project(r_pos + v3(0, 1.3, 0), w, h)
        if pl and pr:
            dist_ft = int(round(100 + 135 * shear_boost))
            txt = f"Distance: ~{dist_ft} ft" if shear_boost < 0.75 else "Distance: >200 ft"
            sub = "3 hours later" if t >= 9.02 else ""
            prog = smoothstep(t, 6.75, 7.55)
            ov.measure_span((pl[0], pl[1]), (pr[0], pr[1]), txt, subtext=sub,
                            alpha=a_span, color=COL_AMBER, offset_y_1080=-58, progress=prog)

    a_id = fade_env(t, 32.00, 36.80, fi=0.45, fo=0.50)
    if a_id > 0.01:
        pl = cam.project(l_pos + v3(0, 1.8, 0), w, h)
        pr = cam.project(r_pos + v3(0, 1.3, 0), w, h)
        if pl:
            ov.dot((pl[0], pl[1]), r_1080=7.0, color=COL_AMBER, alpha=a_id)
            ov.label("Closer to Saturn", pl[0], pl[1] - 48 * ov.s, size_1080=48, weight="medium", color=COL_WHITE, alpha=a_id)
        if pr:
            ov.dot((pr[0], pr[1]), r_1080=6.0, color=COL_WHITE, alpha=a_id * 0.85)


def _render_seq03(fb, ov, t, w, h):
    a = fb.assets
    dt = t - 39.52
    sat_radius = 900.0
    sat_center = v3(-1150.0, -320.0, 2100.0)
    sat_dir = norm(sat_center)
    cass_pos = v3(0.0 + 0.25 * dt, 0.4 + 0.06 * math.sin(dt * 0.4), 0.0 + 0.55 * dt)
    cass_rot = (0.18, -0.68 + 0.04 * dt, 0.12)

    if dt < 8.6:
        u = smootherstep(dt, 0.0, 8.6)
        cam_pos = cass_pos + v3(lerp(-6.5, 4.8, u), lerp(2.8, 1.4, u), lerp(-10.5, -7.2, u))
        look = lerp(cass_pos + v3(-0.6, -0.2, 0.0), cass_pos + v3(0.4, -0.8, 2.5), u)
        fov = lerp(45.0, 42.0, u)
        cam = Camera(cam_pos, look, fov_deg=fov)
        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=0.62 + 0.005 * t,
                                 sky_gain=SKY_DARK, ring_half_thick=0.0018, ring_alpha_scale=0.95)
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.cassini, mat4_trs(cass_pos, cass_rot, 3.3),
                       double_sided=True, sat_bounce=0.65)
        a_lbl = fade_env(t, 42.8, 46.8, fi=0.4, fo=0.45)
        if a_lbl > 0.01:
            ov.label("Cassini: 13 years at Saturn", w * 0.5, h * 0.87, size_1080=58, weight="medium", color=COL_WHITE, alpha=a_lbl)
    else:
        u_zoom = smootherstep(dt, 8.6, 13.0)
        cam_pos = v3(0.0, lerp(58.0, 17.5, u_zoom), lerp(-35.0, -10.0, u_zoom))
        cam = Camera(cam_pos, v3(0.0, 0.0, 12.0), fov_deg=lerp(42.0, 36.0, u_zoom))
        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-1600, -120, 2600), sat_radius=1100.0, sat_rot=0.66,
                                 sky_gain=SKY_DARK, ring_half_thick=0.0015, ring_alpha_scale=0.82)
        _draw_mid_bridge(fb, cam, t, sat_dir, z_offset=20.0, y_offset=0.0, scale_mult=0.75)
        _draw_local_ring_instances(fb, cam, t, sat_dir, shear_rate=0.04)

        rng_px = np.random.default_rng(5178)
        n_px = 140
        px_x = rng_px.normal(0.0, 2.6, n_px).astype(np.float32)
        px_y = rng_px.normal(0.0, 0.9, n_px).astype(np.float32)
        px_z = (12.0 + rng_px.normal(0.0, 3.2, n_px) - 0.06 * px_x * dt).astype(np.float32)
        px_r = (0.14 + 0.42 * np.power(rng_px.uniform(0, 1, n_px), 2.2)).astype(np.float32)
        px_sc = np.stack([px_r * rng_px.uniform(0.75, 1.3, n_px), px_r * rng_px.uniform(0.7, 1.2, n_px), px_r * rng_px.uniform(0.75, 1.3, n_px)], axis=1).astype(np.float32)
        px_rot = (rng_px.uniform(0, 6.28, (n_px, 3)) + rng_px.uniform(-0.3, 0.3, (n_px, 3)) * t).astype(np.float32)
        px_lum = rng_px.uniform(0.70, 0.97, (n_px, 1)).astype(np.float32)
        px_col = np.clip(np.hstack([px_lum * 0.97, px_lum * 1.00, px_lum * 1.05]), 0.55, 0.99).astype(np.float32)
        px_arch = rng_px.integers(0, 12, size=n_px, dtype=np.int32)
        fb.render_rock_instances(cam, SUN_DIR, sat_dir, np.stack([px_x, px_y, px_z], axis=1), px_rot, px_sc, px_col, px_arch, sat_bounce=0.58)

        a_grid = fade_env(t, 48.6, 55.1, fi=0.5, fo=0.45)
        if a_grid > 0.01:
            cell = lerp(64.0, 290.0, smootherstep(t, 49.0, 52.0)) * ov.s
            cx, cy = w * 0.5, h * 0.5
            outer_a = a_grid * (1.0 - 0.65 * smoothstep(t, 51.0, 52.8)) * 0.32
            for gi in (-1.5, -0.5, 0.5, 1.5):
                ov.line((cx + gi * cell, cy - 1.5 * cell), (cx + gi * cell, cy + 1.5 * cell), color=COL_MUTED, alpha=outer_a, width_1080=1.5)
                ov.line((cx - 1.5 * cell, cy + gi * cell), (cx + 1.5 * cell, cy + gi * cell), color=COL_MUTED, alpha=outer_a, width_1080=1.5)
            h_c = 0.5 * cell
            p_tl, p_tr, p_br, p_bl = (cx-h_c, cy-h_c), (cx+h_c, cy-h_c), (cx+h_c, cy+h_c), (cx-h_c, cy+h_c)
            ov.line(p_tl, p_tr, color=COL_AMBER, alpha=a_grid * 0.92, width_1080=2.8)
            ov.line(p_tr, p_br, color=COL_AMBER, alpha=a_grid * 0.92, width_1080=2.8)
            ov.line(p_br, p_bl, color=COL_AMBER, alpha=a_grid * 0.92, width_1080=2.8)
            ov.line(p_bl, p_tl, color=COL_AMBER, alpha=a_grid * 0.92, width_1080=2.8)

            a_px = fade_env(t, 51.35, 55.0, fi=0.30, fo=0.40)
            if a_px > 0.01:
                ov.label("1 pixel", cx, cy - h_c - 56 * ov.s, size_1080=68, weight="medium", color=COL_WHITE, alpha=a_px)
                ov.label("Dozens of ice chunks inside", cx, cy + h_c + 56 * ov.s, size_1080=46, weight="regular", color=COL_MUTED, alpha=a_px * 0.94)


def _render_seq04(fb, ov, t, w, h):
    a = fb.assets
    star_dir = norm(v3(0.05, -0.01, 1.0))

    if t < 64.60:
        u = smootherstep(t, 55.52, 64.60)
        sat_center = v3(-1400.0, -140.0, 2200.0)
        sat_dir = norm(sat_center)
        cass_pos = v3(-5.8 + 0.6 * u, 2.2 - 0.5 * u, 4.5)
        cam_pos = v3(-11.5 + 3.0 * u, 4.6 - 1.2 * u, -6.0 + 1.5 * u)
        cam = Camera(cam_pos, v3(1.5, -0.2, 22.0), fov_deg=48.0)
        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=sat_center, sat_radius=820.0, sat_rot=0.72 + 0.004 * t,
                                 sky_gain=SKY_DARK, ring_half_thick=0.0020, ring_alpha_scale=0.92)
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.cassini, mat4_trs(cass_pos, (0.12, -0.45, 0.08), 2.5),
                       double_sided=True, sat_bounce=0.65)
        vis, sxy = fb.render_occulted_star(cam, norm(v3(0.16, -0.02 - 0.03 * u, 0.98)),
                                           color=(0.82, 0.92, 1.0), intensity=3.6, radius_px=4.4)
        a_ray = fade_env(t, 59.0, 64.3, fi=0.5, fo=0.45)
        if a_ray > 0.01:
            pc = cam.project(cass_pos + v3(0.8, 0.3, 0.4), w, h)
            if pc and sxy[0] > 0:
                ov.line((pc[0], pc[1]), sxy, color=COL_AMBER, alpha=a_ray * 0.55, width_1080=2.0)
                ov.dot(sxy, r_1080=5.5, color=COL_WHITE, alpha=a_ray * 0.85)
    else:
        desc = smootherstep(t, 64.60, 69.25)
        slide = smootherstep(t, 70.35, 73.20)
        cam_pos = v3(0.0 + 4.35 * slide, lerp(6.8, 0.05, desc), 0.0)
        cam = Camera(cam_pos, cam_pos + star_dir * 40.0, fov_deg=44.0)
        sat_dir = norm(v3(-0.70, 0.05, 0.71))

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-2600, -180, 1400), sat_radius=1200.0, sat_rot=0.78,
                                 draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)
        rf = _get_ring_field()
        z_mod = ((rf["z"] - 0.04 * rf["x"] * t + 90.0) % 245.0) - 90.0
        pos_f = np.stack([rf["x"], rf["y"], z_mod], axis=1).astype(np.float32)
        gap_x = 4.35 + 0.05 * pos_f[:, 2]
        in_gap = (pos_f[:, 2] > 1.0) & (np.abs(pos_f[:, 0] - gap_x) < 2.2) & (np.abs(pos_f[:, 1]) < 2.2)
        pos_f[in_gap, 0] += np.where(pos_f[in_gap, 0] >= gap_x[in_gap], 3.2, -3.2)
        in_desc = (pos_f[:, 2] > 1.0) & (pos_f[:, 2] < 35.0) & (np.abs(pos_f[:, 0] - 0.05 * pos_f[:, 2]) < 2.4) & (pos_f[:, 1] > 1.4)
        pos_f[in_desc, 0] -= 4.0
        rot_f = (rf["rot0"] + rf["omega"] * t).astype(np.float32)
        fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_f, rot_f, rf["scales"], rf["cols"], rf["arch"], sat_bounce=0.52)

        occ_pos = v3(0.58, -0.06, 11.5)
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock,
                       mat4_trs(occ_pos, (0.4 + 0.14 * t, 0.9 + 0.18 * t, 0.2), (2.15, 1.85, 1.95)),
                       tex=a.ice_tex, tint=(0.96, 0.99, 1.04), rough=0.45, sat_bounce=0.58)
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock_right,
                       mat4_trs(v3(8.4, 0.10, 13.0), (0.7 - 0.15 * t, 1.2 + 0.2 * t, 0.3), (1.95, 1.75, 1.80)),
                       tex=a.ice_tex, tint=(0.94, 0.98, 1.04), rough=0.47, sat_bounce=0.55)

        vis, sxy = fb.render_occulted_star(cam, star_dir, color=(0.82, 0.92, 1.0), intensity=4.0, radius_px=5.0)


def _render_seq05(fb, ov, t, w, h):
    sat_dir = norm(v3(-0.70, 0.05, 0.71))

    if t < 86.20:
        u = (t - 74.08) / (86.20 - 74.08)
        star_dir = norm(v3(0.0, 0.0, 1.0))
        cam_x = lerp(-24.0, 24.0, u)
        cam_pos = v3(cam_x, 0.2, -16.0)
        cam = Camera(cam_pos, cam_pos + star_dir * 40.0, fov_deg=44.0)
        fb.render_sky_and_saturn(cam, SUN_DIR, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK)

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
        rot_all = (rng.uniform(0, 6.28, (n_tot, 3)) + rng.uniform(-0.2, 0.2, (n_tot, 3)) * t).astype(np.float32)
        lum = rng.uniform(0.68, 0.96, (n_tot, 1)).astype(np.float32)
        col_all = np.clip(np.hstack([lum * 0.97, lum * 1.00, lum * 1.05]), 0.50, 0.99).astype(np.float32)
        arch_all = rng.integers(0, 12, size=n_tot, dtype=np.int32)
        fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_all, rot_all, sc_all, col_all, arch_all, sat_bounce=0.50)

        vis, sxy = fb.render_occulted_star(cam, star_dir, color=(0.82, 0.93, 1.0), intensity=3.8, radius_px=4.8)

        a_tr = fade_env(t, 75.0, 85.8, fi=0.45, fo=0.45)
        if a_tr > 0.01:
            x_left, x_right = w * 0.20, w * 0.80
            y_base = h * 0.86
            amp_h = h * 0.085
            ov.line((x_left, y_base), (x_right, y_base), color=COL_MUTED, alpha=a_tr * 0.35, width_1080=1.8)
            n_pts = 96
            cur_i = int(clamp(u, 0.0, 1.0) * (n_pts - 1))
            pts = []
            for k in range(cur_i + 1):
                uk = k / (n_pts - 1)
                tr_val = 0.92 - 0.42 * smoothstep(uk, 0.36, 0.58) - 0.50 * smoothstep(uk, 0.64, 0.80)
                tr_val += 0.06 * math.sin(uk * 55.0) * (1.0 - smoothstep(uk, 0.72, 0.85))
                tr_val = clamp(tr_val, 0.0, 1.0)
                pts.append((lerp(x_left, x_right, uk), y_base - tr_val * amp_h))
            for k in range(len(pts) - 1):
                ov.line(pts[k], pts[k+1], color=COL_AMBER, alpha=a_tr * 0.92, width_1080=3.0)
            if pts:
                ov.dot(pts[-1], r_1080=6.0, color=COL_WHITE, alpha=a_tr)
            ov.label("Transmitted starlight", x_left, y_base + 48 * ov.s, size_1080=46, weight="regular",
                     color=COL_WHITE, alpha=a_tr * 0.92, anchor="lm")
    else:
        wf = _get_wake_field()
        rot_open = smootherstep(t, 91.20, 96.80)
        rot_back = smootherstep(t, 99.50, 104.20)
        az_deg = 112.0 - 90.0 * rot_open + 55.0 * rot_back
        az = math.radians(az_deg)
        dist = 36.0
        elev_y = 7.5
        cam_pos = v3(dist * math.sin(az), elev_y, -dist * math.cos(az))
        cam = Camera(cam_pos, v3(0.0, -0.5, 0.0), fov_deg=46.0)
        fb.render_sky_and_saturn(cam, SUN_DIR, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK)

        pos_w = np.stack([wf["x"], wf["y"], wf["z"]], axis=1).astype(np.float32)
        rot_w = (wf["rot0"] + wf["omega"] * t).astype(np.float32)
        fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_w, rot_w, wf["scales"], wf["cols"], wf["arch"], sat_bounce=0.52)

        star_ray = norm(v3(0.0, -0.5, 0.0) - cam_pos)
        vis, _ = fb.render_occulted_star(cam, star_ray, color=(0.86, 0.94, 1.0), intensity=3.4, radius_px=4.6)

        a_ang = fade_env(t, 91.5, 102.5, fi=0.45, fo=0.5)
        if a_ang > 0.01:
            aligned = 1.0 - min(1.0, abs(az_deg - 22.0) / 45.0)
            lbl = "Looking along the gaps: starlight passes through" if aligned > 0.55 else "Looking across the ice: starlight blocked"
            ov.label(lbl, w * 0.5, h * 0.88, size_1080=52, weight="medium", color=COL_WHITE, alpha=a_ang * 0.94)


def _render_seq06(fb, ov, t, w, h):
    wf = _get_wake_field()
    sat_dir = norm(v3(-0.72, 0.06, 0.69))

    asc = smootherstep(t, 105.0, 111.5)
    along = smootherstep(t, 111.5, 115.0)
    across = smootherstep(t, 115.0, 119.5)

    az = math.radians(lerp(72.0, 22.0, asc) + 86.0 * across)
    cam_y = lerp(11.0, 68.0, asc) - 8.0 * along + 12.0 * across
    cam_dist = lerp(34.0, 74.0, asc)
    drift_z = 16.0 * along
    cam_pos = v3(cam_dist * math.sin(az), cam_y, -cam_dist * math.cos(az) + drift_z)
    cam = Camera(cam_pos, v3(0.0, 0.0, drift_z * 0.6), fov_deg=48.0)

    fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-2400, -180, 1200), sat_radius=1100.0, sat_rot=0.82,
                             draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)
    pos_w = np.stack([wf["x"], wf["y"], wf["z"]], axis=1).astype(np.float32)
    rot_w = (wf["rot0"] + wf["omega"] * t).astype(np.float32)
    fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_w, rot_w, wf["scales"], wf["cols"], wf["arch"], sat_bounce=0.55)

    a_title = fade_env(t, 119.65, 122.40, fi=0.35, fo=0.40)
    if a_title > 0.01:
        ov.label("Self-gravity wakes", w * 0.5, h * 0.85, size_1080=72, weight="medium", color=COL_WHITE, alpha=a_title)


def _render_seq07(fb, ov, t, w, h):
    wf = _get_wake_field()
    n_bg = wf["n_bg"]
    sat_dir = norm(v3(-1.0, 0.0, 0.0))

    u_focus = smootherstep(t, 124.0, 128.5)
    u_inner = smootherstep(t, 138.0, 142.8) * (1.0 - smoothstep(t, 149.0, 155.0))
    u_pull = smootherstep(t, 153.5, 164.0)

    cam_pos = v3(
        lerp(14.0, 8.0, u_focus) - 9.0 * u_inner + 8.0 * u_pull,
        lerp(66.0, 46.0, u_focus) - 6.0 * u_inner + 14.0 * u_pull,
        lerp(-58.0, -44.0, u_focus) + 10.0 * u_inner - 14.0 * u_pull,
    )
    look = v3(-3.5 * u_inner, 0.0, 4.0 * u_inner + 6.0 * u_pull)
    cam = Camera(cam_pos, look, fov_deg=46.0)

    fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-2600, -150, 900), sat_radius=1200.0, sat_rot=0.88 + 0.005 * t,
                             draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)

    condense = smootherstep(t, 126.5, 137.5)
    shear_phase = smootherstep(t, 138.5, 157.5)
    disperse = smootherstep(t, 156.0, 165.0)

    x = wf["x"].copy()
    y = wf["y"].copy()
    z = wf["z"].copy()

    tl_dt = max(0.0, t - 122.5)
    z[:n_bg] = ((z[:n_bg] - 0.14 * x[:n_bg] * tl_dt + 125.0) % 250.0) - 125.0

    xc0 = x[n_bg:]
    zc0 = z[n_bg:]
    grav_pull = 0.56 * condense * (1.0 - 0.65 * disperse)
    xc = xc0 * (1.0 - grav_pull)
    zc = zc0 * (1.0 - grav_pull)
    shear_k = 3.8 * shear_phase + 2.4 * disperse
    zc = zc - shear_k * xc
    split_sign = np.where(xc0 >= 0, 1.0, -1.0)
    xc = xc + split_sign * (8.5 * disperse * (0.4 + 0.6 * np.abs(zc0) / 10.0))
    zc = zc + split_sign * (-6.0 * disperse)

    x[n_bg:] = xc
    z[n_bg:] = zc

    pos_w = np.stack([x, y, z], axis=1).astype(np.float32)
    rot_w = (wf["rot0"] + wf["omega"] * (t * 2.5)).astype(np.float32)
    fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_w, rot_w, wf["scales"], wf["cols"], wf["arch"], sat_bounce=0.58)

    a_tl = fade_env(t, 123.5, 128.0, fi=0.35, fo=0.40)
    if a_tl > 0.01:
        ov.label("Time-compressed simulation", w * 0.5, h * 0.10, size_1080=46, weight="regular", color=COL_MUTED, alpha=a_tl * 0.90)

    a_sh = fade_env(t, 140.5, 154.0, fi=0.45, fo=0.50)
    if a_sh > 0.01:
        p_in0 = cam.project(v3(-6.0, 1.0, 8.0), w, h)
        p_in1 = cam.project(v3(-6.0, 1.0, 22.0), w, h)
        if p_in0 and p_in1:
            ov.line((p_in0[0], p_in0[1]), (p_in1[0], p_in1[1]), color=COL_AMBER, alpha=a_sh * 0.9, width_1080=3.0)
            ov.dot((p_in1[0], p_in1[1]), r_1080=6.5, color=COL_AMBER, alpha=a_sh)
            ov.label("Inner orbit: faster", max(w * 0.06, p_in1[0] - 28 * ov.s), p_in1[1] - 36 * ov.s,
                     size_1080=48, weight="medium", color=COL_WHITE, alpha=a_sh, anchor="rm")
        a_out = fade_env(t, 149.8, 154.0, fi=0.40, fo=0.45)
        if a_out > 0.01:
            p_out0 = cam.project(v3(7.0, 1.0, -4.0), w, h)
            p_out1 = cam.project(v3(7.0, 1.0, -16.0), w, h)
            if p_out0 and p_out1:
                ov.line((p_out0[0], p_out0[1]), (p_out1[0], p_out1[1]), color=COL_WHITE, alpha=a_out * 0.85, width_1080=2.6)
                ov.dot((p_out1[0], p_out1[1]), r_1080=6.0, color=COL_WHITE, alpha=a_out)
                ov.label("Outer orbit: slower", min(w * 0.94, p_out1[0] + 28 * ov.s), p_out1[1] + 28 * ov.s,
                         size_1080=48, weight="medium", color=COL_WHITE, alpha=a_out, anchor="lm")


def _render_seq08(fb, ov, t, w, h):
    a = fb.assets
    sat_center = v3(-1550.0, -240.0, 2900.0)
    sat_radius = 1150.0
    sat_dir = norm(sat_center)

    ext_u = smootherstep(t, 171.2, 174.5) * (1.0 - smootherstep(t, 177.2, 180.0))

    t_tap = 187.76
    dt_tap = t - t_tap
    if dt_tap < 0.0:
        sep = 2.55 + (-dt_tap) * 0.30
        a_rot = (0.3 + 0.16 * t, 0.8 + 0.22 * t, 0.1 + 0.08 * t)
        b_rot = (0.7 - 0.18 * t, 1.5 + 0.20 * t, 0.3 - 0.10 * t)
    else:
        sep = 2.55 + dt_tap * 0.14
        a_rot = (0.3 + 0.16 * t + 0.18 * dt_tap, 0.8 + 0.22 * t - 0.22 * dt_tap, 0.1 + 0.08 * t + 0.12 * dt_tap)
        b_rot = (0.7 - 0.18 * t - 0.20 * dt_tap, 1.5 + 0.20 * t + 0.28 * dt_tap, 0.3 - 0.10 * t - 0.15 * dt_tap)

    pos_a = v3(-0.52 * sep, 0.05, 8.5)
    pos_b = v3(+0.48 * sep, -0.05, 8.6)

    cam_pos = v3(lerp(-0.2, 18.0, ext_u), lerp(0.8, 22.0, ext_u), lerp(-0.8, -24.0, ext_u))
    look = lerp(v3(0.0, 0.0, 8.5), v3(-12.0, 2.0, 40.0), ext_u)
    cam = Camera(cam_pos, look, fov_deg=lerp(44.0, 52.0, ext_u))

    fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=0.92 + 0.006 * t,
                             sky_gain=SKY_DARK, ring_half_thick=0.0014, ring_alpha_scale=0.90)
    _draw_local_ring_instances(fb, cam, t, sat_dir, shear_rate=0.045, z_shift=-42.0 * ext_u * (t - 170.0))

    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock,
                   mat4_trs(pos_a, a_rot, (1.45, 1.32, 1.38)),
                   tex=a.ice_tex, tint=(0.98, 1.00, 1.04), rough=0.44, sat_bounce=0.60)
    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock_right,
                   mat4_trs(pos_b, b_rot, (1.15, 1.08, 1.12)),
                   tex=a.ice_tex, tint=(0.94, 0.98, 1.04), rough=0.48, sat_bounce=0.55)

    a_spd = fade_env(t, 174.40, 178.40, fi=0.35, fo=0.40)
    if a_spd > 0.01:
        ov.label("Orbital speed: ~10 miles/sec", w * 0.5, h * 0.84, size_1080=68, weight="medium", color=COL_WHITE, alpha=a_spd)
        ov.label("Outer A ring", w * 0.5, h * 0.91, size_1080=46, weight="regular", color=COL_MUTED, alpha=a_spd * 0.92)


def _render_seq09(fb, ov, t, w, h):
    a = fb.assets
    sat_dir = norm(v3(-0.65, 0.02, 0.76))

    up_u = smootherstep(t, 190.8, 193.8) * (1.0 - smootherstep(t, 194.6, 197.2))
    side_u = smootherstep(t, 194.8, 198.4)
    house_u = fade_env(t, 201.80, 209.20, fi=0.60, fo=0.55)

    cam_pos = v3(lerp(0.0, 2.0, side_u), lerp(0.2, 0.0, side_u), lerp(-2.0, -34.0, side_u))
    look_y = 26.0 * up_u
    cam = Camera(cam_pos, v3(lerp(0.0, 2.0, side_u), look_y, 8.0), fov_deg=44.0)

    fb.render_sky_and_saturn(cam, SUN_DIR, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK)

    _draw_local_ring_instances(fb, cam, t, sat_dir, shear_rate=0.05, y_scale=1.0)
    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock,
                   mat4_trs(v3(6.5 + 0.4 * (t - 195.0), 1.4, -4.0), (0.3 + 0.2 * t, 0.5 + 0.18 * t, 0.1), 1.35),
                   tex=a.ice_tex, tint=(0.98, 1.00, 1.04), rough=0.44)
    fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock_right,
                   mat4_trs(v3(14.5 - 0.35 * (t - 195.0), -1.8, -2.0), (0.6 - 0.15 * t, 1.1 + 0.22 * t, 0.2), 1.15),
                   tex=a.ice_tex, tint=(0.94, 0.98, 1.04), rough=0.48)

    p_top = cam.project(v3(2.0, +4.5, 0.0), w, h)
    p_bot = cam.project(v3(2.0, -4.5, 0.0), w, h)

    gx = w * lerp(0.50, 0.38, house_u)
    a_30 = fade_env(t, 199.10, 209.10, fi=0.40, fo=0.45)
    if a_30 > 0.01 and p_top and p_bot:
        ov.vertical_measure(gx, p_top[1], p_bot[1], "Ring thickness: ~30 ft", subtext="",
                            alpha=a_30, color=COL_AMBER, side=1)
        ov.line((gx, p_top[1]), (w * 0.94, p_top[1]), color=COL_AMBER, alpha=a_30 * 0.28, width_1080=1.5)
        ov.line((gx, p_bot[1]), (w * 0.94, p_bot[1]), color=COL_AMBER, alpha=a_30 * 0.28, width_1080=1.5)

    if house_u > 0.01 and p_top and p_bot:
        panel_w = int(round(w * 0.34))
        div_x = panel_w
        ov.line((div_x, h * 0.14), (div_x, h * 0.86), color=COL_AMBER, alpha=house_u * 0.45, width_1080=1.8)
        ov.label("Scale reference", div_x * 0.5, p_top[1] - 58 * ov.s, size_1080=46, weight="regular",
                 color=COL_MUTED, alpha=house_u * 0.94)
        ov.label("Three-story house", div_x * 0.5, p_bot[1] + 58 * ov.s, size_1080=52, weight="medium",
                 color=COL_WHITE, alpha=house_u * 0.96)

        x_cut = int(div_x)
        fb.hdr[:, :x_cut, :] *= (1.0 - 0.72 * house_u)
        fb.zbuf[:, :x_cut] = 1e20
        house_world = cam.pos + cam.fwd * 34.0 - cam.right * 15.8
        house_mat = mat4_trs(v3(float(house_world[0]), -4.5, 0.0), (0.0, 0.45 + 0.08 * math.sin((t - 202.0) * 0.4), 0.0), 9.0)
        fb.render_mesh(cam, norm(v3(-0.55, 0.58, -0.60)), v3(0, 1, 0), a.bim_house, house_mat,
                       tint=(0.56 * house_u, 0.64 * house_u, 0.74 * house_u),
                       metal=0.05, rough=0.78, sat_bounce=0.14, double_sided=True, ambient=0.10)
        ov.line((w * 0.05, p_top[1]), (gx, p_top[1]), color=COL_AMBER, alpha=house_u * 0.45, width_1080=1.5)
        ov.line((w * 0.05, p_bot[1]), (gx, p_bot[1]), color=COL_AMBER, alpha=house_u * 0.45, width_1080=1.5)


def _render_seq10(fb, ov, t, w, h):
    sat_radius = 1000.0
    sat_center = v3(0.0, 0.0, 0.0)

    if t < 216.20:
        u_pull = smootherstep(t, 209.44, 215.10)
        dist_from_edge = 22.0 * (170.0 ** u_pull)
        cam_r = 2270.0 + dist_from_edge
        cam_pos = v3(0.0, 0.0, -cam_r)
        cam = Camera(cam_pos, v3(0.0, 0.0, 0.0), fov_deg=44.0)

        edge_fade = 1.0 - smootherstep(u_pull, 0.78, 0.97)
        fb.render_sky_and_saturn(
            cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=0.98 + 0.005 * t,
            draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
            ring_half_thick=0.00009, ring_alpha_scale=0.95 * (0.04 + 0.96 * edge_fade),
        )
        if u_pull < 0.72:
            rf = _get_ring_field()
            pos_edge = np.stack([rf["x"] * 1.6, rf["y"] * 0.42, -2270.0 + rf["z"] * 0.25], axis=1).astype(np.float32)
            rot_edge = (rf["rot0"] + rf["omega"] * t).astype(np.float32)
            fb.render_rock_instances(cam, SUN_DIR, v3(0, 0, 1), pos_edge, rot_edge, rf["scales"] * 0.58, rf["cols"], rf["arch"], sat_bounce=0.52)
        if 0.10 < u_pull < 0.85:
            mb = _get_mid_bridge_field()
            pos_mb = np.stack([mb["x"] * 2.2, mb["y"] * 0.35, -2268.0 + mb["z"] * 0.25], axis=1).astype(np.float32)
            rot_mb = (mb["rot0"] + mb["omega"] * t).astype(np.float32)
            fb.render_rock_instances(cam, SUN_DIR, v3(0, 0, 1), pos_mb, rot_mb, mb["scales"] * 1.15, mb["cols"], mb["arch"], sat_bounce=0.48)
    else:
        u_tilt = smootherstep(t, 216.20, 218.85)
        u_keeler = smootherstep(t, 219.20, 226.20)

        elev_deg = lerp(0.0, 14.5, u_tilt) + 12.0 * u_keeler
        elev = math.radians(elev_deg)
        cam_dist = lerp(6010.0, 5600.0, u_tilt)
        base_pos = v3(0.0, cam_dist * math.sin(elev), -cam_dist * math.cos(elev))
        keeler_approach = v3(-340.0, 420.0, -2420.0)
        cam_pos = lerp(base_pos, keeler_approach, u_keeler)
        look = lerp(v3(0.0, 0.0, 0.0), v3(120.0, 0.0, -2258.0), u_keeler)
        cam = Camera(cam_pos, look, fov_deg=lerp(44.0, 38.0, u_keeler))

        fb.render_sky_and_saturn(
            cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=1.01 + 0.005 * t,
            draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
            ring_half_thick=lerp(0.00009, 0.0018, u_tilt),
            ring_alpha_scale=lerp(0.04, 1.0, smoothstep(u_tilt, 0.04, 0.35)),
            keeler_detail=True, keeler_r=2.2645, keeler_half_w=0.0016,
            daphnis_phi=-0.42, wave_amp=0.0005, wave_k=280.0,
        )


def _render_seq11_seq12(fb, ov, t, w, h):
    a = fb.assets
    kr = _get_keeler_edge_rocks()

    gap_hw = 21.0
    sat_radius = 60268.0
    sat_dir = norm(v3(-0.98, -0.02, 0.14))

    if t < 246.16:
        daph_z_eff = 105.0
        u_enter = smootherstep(t, 226.20, 232.00)
        u_near = smootherstep(t, 232.00, 236.80)
        u_cross = smootherstep(t, 236.80, 241.20)
        u_both = smootherstep(t, 241.20, 246.16)

        cam_x = lerp(-24.0, -16.0, u_enter) + lerp(0.0, -6.0, u_near) + 34.0 * u_cross - 12.0 * u_both
        cam_y = lerp(34.0, 12.5, u_enter) - 2.5 * u_near + 8.0 * u_cross + 14.0 * u_both
        cam_z = lerp(-95.0, -48.0, u_enter) + 22.0 * u_near + 20.0 * u_cross + 28.0 * u_both
        look_x = lerp(-4.0, -21.0, u_near) + 38.0 * u_cross - 17.0 * u_both
        look_y = -1.0
        look_z = cam_z + 44.0
        fov = 48.0
    else:
        daph_z_eff = 0.0 + 0.32 * (t - 250.44)
        u_spot = smootherstep(t, 246.16, 251.50)
        u_close = smootherstep(t, 251.50, 257.80)
        u_far = smootherstep(t, 259.50, 264.80)
        u_hero = smootherstep(t, 264.80, 269.40)

        p0 = v3(0.0, 24.0, daph_z_eff - 62.0)
        p1 = v3(-6.5, 6.2, daph_z_eff - 19.5)
        p2 = v3(-4.0, 24.0, daph_z_eff - 52.0)
        p3 = v3(-16.0, 34.0, daph_z_eff - 44.0)

        cam_pos = lerp(p0, p1, u_spot)
        cam_pos = lerp(cam_pos, p1 + v3(2.2, -1.0, 4.0), u_close)
        cam_pos = lerp(cam_pos, p2, u_far)
        cam_pos = lerp(cam_pos, p3, u_hero)

        l0 = v3(0.0, 0.0, daph_z_eff)
        l_far = v3(14.0, 0.0, daph_z_eff - 12.0)
        l_hero = v3(0.0, 0.0, daph_z_eff + 6.0)
        look = lerp(l0, l_far, u_far * (1.0 - u_hero))
        look = lerp(look, l_hero, u_hero)
        cam_x, cam_y, cam_z = float(cam_pos[0]), float(cam_pos[1]), float(cam_pos[2])
        look_x, look_y, look_z = float(look[0]), float(look[1]), float(look[2])
        fov = lerp(45.0, 52.0, u_hero)

    cam = Camera(v3(cam_x, cam_y, cam_z), v3(look_x, look_y, look_z), fov_deg=fov)

    sat_c_exact = v3(-2.2645 * sat_radius, 0.0, daph_z_eff)
    fb.render_sky_and_saturn(
        cam, SUN_DIR, sat_center=sat_c_exact, sat_radius=sat_radius, sat_rot=1.12 + 0.003 * t,
        draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
        ring_r_in=1.235, ring_r_out=2.272, ring_half_thick=0.00018, ring_alpha_scale=0.88,
        keeler_detail=True, keeler_r=2.2645, keeler_half_w=21.0 / sat_radius,
        daphnis_phi=0.0, wave_amp=11.5 / sat_radius, wave_k=3600.0,
    )

    dz = kr["z"] - daph_z_eff
    side = kr["side"]
    arc_curve = -(dz * dz) / 18000.0

    if t < 246.16:
        ph_in = (kr["z"] + 12.0) * 0.25
        ph_out = (kr["z"] - 8.0) * 0.25
        w_in = 7.4 * (0.76 * np.sin(ph_in) + 0.24 * np.sin(2.0 * ph_in - 0.5)) * np.exp(-np.maximum(0.0, kr["depth"]) / 13.0)
        w_out = 7.4 * (0.76 * np.sin(ph_out) + 0.24 * np.sin(2.0 * ph_out - 0.5)) * np.exp(-np.maximum(0.0, kr["depth"]) / 13.0)
        wave_disp = np.where(side < 0, w_in, -w_out)
    else:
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
    rot_kr = (kr["rot0"] + kr["omega"] * t).astype(np.float32)
    fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_kr, rot_kr, kr["scales"], kr["cols"], kr["arch"], sat_bounce=0.56)

    if t >= 246.16:
        daph_pos = v3(0.0, 0.0, daph_z_eff)
        daph_mat = mat4_trs(daph_pos, (0.04, 0.35 + 0.08 * (t - 250.0), 0.02), (4.3, 3.3, 3.9))
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.daphnis, daph_mat,
                       tint=(0.90, 0.89, 0.87), metal=0.02, rough=0.88, sat_bounce=0.42,
                       double_sided=True, ambient=0.04)

    a_kg = fade_env(t, 226.40, 230.20, fi=0.35, fo=0.40)
    if a_kg > 0.01:
        ov.label("Keeler Gap", w * 0.5, h * 0.85, size_1080=72, weight="medium", color=COL_WHITE, alpha=a_kg)

    a_26 = fade_env(t, 238.10, 242.80, fi=0.35, fo=0.45)
    if a_26 > 0.01:
        p_in = cam.project(v3(-gap_hw, 0.0, cam_z + 42.0), w, h)
        p_out = cam.project(v3(+gap_hw, 0.0, cam_z + 42.0), w, h)
        if p_in and p_out:
            ov.measure_span((p_in[0], p_in[1]), (p_out[0], p_out[1]), "Keeler Gap: 26 miles", subtext="",
                            alpha=a_26, color=COL_AMBER, offset_y_1080=-58, progress=smoothstep(t, 238.10, 239.10))

    a_may = fade_env(t, 246.60, 250.10, fi=0.35, fo=0.40)
    if a_may > 0.01:
        ov.label("May 2005", w * 0.5, h * 0.14, size_1080=62, weight="medium", color=COL_WHITE, alpha=a_may)

    a_daph = fade_env(t, 254.00, 260.20, fi=0.35, fo=0.45)
    if a_daph > 0.01:
        pd = cam.project(v3(0.0, 3.8, daph_z_eff), w, h)
        if pd:
            ov.label("Daphnis", pd[0], pd[1] - 62 * ov.s, size_1080=70, weight="medium", color=COL_WHITE, alpha=a_daph)
    a_5m = fade_env(t, 256.20, 260.40, fi=0.30, fo=0.40)
    if a_5m > 0.01:
        p0 = cam.project(v3(-4.1, -3.6, daph_z_eff), w, h)
        p1 = cam.project(v3(+4.1, -3.6, daph_z_eff), w, h)
        if p0 and p1:
            ov.measure_span((p0[0], p0[1]), (p1[0], p1[1]), "Diameter: ~5 miles", alpha=a_5m, color=COL_AMBER,
                            offset_y_1080=60, progress=smoothstep(t, 256.20, 257.10))

    a_tr = fade_env(t, 261.20, 269.66, fi=0.45, fo=0.0)
    if a_tr > 0.01:
        pt = cam.project(v3(+22.0, 1.0, daph_z_eff - 18.0), w, h)
        if pt:
            ov.dot((pt[0], pt[1]), r_1080=6.5, color=COL_WHITE, alpha=a_tr * 0.95)
            ov.label("Far edge: trailing wake", max(w*0.05, pt[0]), min(h*0.87, pt[1] + 52 * ov.s), size_1080=50, weight="medium",
                     color=COL_WHITE, alpha=a_tr * 0.96, anchor="lm")
    a_ld = fade_env(t, 266.80, 269.66, fi=0.45, fo=0.0)
    if a_ld > 0.01:
        pl = cam.project(v3(-22.0, 1.0, daph_z_eff + 26.0), w, h)
        if pl:
            ov.dot((pl[0], pl[1]), r_1080=7.0, color=COL_AMBER, alpha=a_ld)
            ov.label("Near edge: leading wake", min(w*0.95, pl[0] - 16 * ov.s), max(h*0.13, pl[1] - 52 * ov.s), size_1080=50, weight="medium",
                     color=COL_WHITE, alpha=a_ld, anchor="rm")


def render_frame(t_sec, width=1920, height=None):
    if height is None:
        height = width * 9 // 16
    t = clamp(float(t_sec), 0.0, DURATION_SEC)
    fb = FrameBuffer(width, height)
    ov = Overlay(width, height)

    if t < 39.52:
        _render_seq01_seq02(fb, ov, t, width, height)
    elif t < 55.52:
        _render_seq03(fb, ov, t, width, height)
    elif t < 74.08:
        _render_seq04(fb, ov, t, width, height)
    elif t < 105.00:
        _render_seq05(fb, ov, t, width, height)
    elif t < 122.50:
        _render_seq06(fb, ov, t, width, height)
    elif t < 165.28:
        _render_seq07(fb, ov, t, width, height)
    elif t < 189.48:
        _render_seq08(fb, ov, t, width, height)
    elif t < 209.44:
        _render_seq09(fb, ov, t, width, height)
    elif t < 226.20:
        _render_seq10(fb, ov, t, width, height)
    else:
        _render_seq11_seq12(fb, ov, t, width, height)

    rgb = fb.finalize(exposure=1.06, bloom_strength=0.14, vignette=0.20)
    rgb = ov.composite(rgb)
    return rgb
