"""
ALLBLACK EP001 — PART 3: Impacts, Origins, Saturn's Core & The A-Ring Spiral
Master Cinematic Director (v1.0.0 — Engine v1.0.4, Assets v1.1.0)
Exact Duration: 06:56.920 (416.920s / 12,508 frames @ 30 FPS)
Seamless Opening Handoff from Part 2 V2 (06:27.760) -> Full-Circle Finale back to Part 1's Two Ice Chunks.
Zero Dead Frames Rule enforced across all 10 sequences.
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

DURATION_SEC = 416.920
FPS = 30
SUN_DIR = norm(v3(0.76, 0.24, 0.60))
SKY_DARK = 0.30

_CACHE = {}

def _get_streak_grains():
    """Sunlit ice grains suspended in the backlit impact streak (SEQ01) & shearing ring."""
    if "streak_grains" in _CACHE:
        return _CACHE["streak_grains"]
    rng = np.random.default_rng(20090811)
    N = 1400
    # 550 grains inside the bright suspended streak (y ~ 5..8), 850 in the shadowed ring plane below
    n_s = 550
    u = rng.uniform(-1.0, 1.0, size=n_s).astype(np.float32)
    x_s = u * 48.0
    z_s = 115.0 + rng.normal(0.0, 3.8, size=n_s).astype(np.float32) + u * 8.0
    y_s = 6.8 + 0.055 * x_s + rng.normal(0.0, 1.35, size=n_s).astype(np.float32)
    r_s = (0.14 + 0.42 * np.power(rng.uniform(0.0, 1.0, size=n_s), 2.4)).astype(np.float32)

    n_b = N - n_s
    x_b = rng.uniform(-80.0, 80.0, size=n_b).astype(np.float32)
    z_b = rng.uniform(-20.0, 160.0, size=n_b).astype(np.float32)
    y_b = rng.normal(0.2, 0.6, size=n_b).astype(np.float32)
    r_b = (0.20 + 0.55 * np.power(rng.uniform(0.0, 1.0, size=n_b), 2.6)).astype(np.float32)

    x = np.concatenate([x_s, x_b])
    y = np.concatenate([y_s, y_b])
    z = np.concatenate([z_s, z_b])
    r = np.concatenate([r_s, r_b])
    scales = np.stack([r * 1.1, r * 0.8, r * 1.1], axis=1).astype(np.float32)
    rot0 = rng.uniform(0.0, 6.28, size=(N, 3)).astype(np.float32)
    omega = rng.uniform(-0.5, 0.5, size=(N, 3)).astype(np.float32)
    # Sunlit grains bright warm-white, shadowed plane dim icy blue-gray
    col_s = np.tile(np.array([[0.98, 0.96, 0.94]], dtype=np.float32), (n_s, 1)) * rng.uniform(0.75, 1.0, (n_s, 1)).astype(np.float32)
    col_b = np.tile(np.array([[0.28, 0.31, 0.36]], dtype=np.float32), (n_b, 1)) * rng.uniform(0.65, 1.0, (n_b, 1)).astype(np.float32)
    cols = np.vstack([col_s, col_b]).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"x": x, "y": y, "z": z, "n_s": n_s, "u": u, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _CACHE["streak_grains"] = data
    return data


def _get_impact_field():
    """Ring ice field + ejecta burst particles for SEQ02 & SEQ05."""
    if "impact_field" in _CACHE:
        return _CACHE["impact_field"]
    rng = np.random.default_rng(20120515)
    N_RING = 1100
    N_EJ = 500
    rx = rng.uniform(-70.0, 70.0, size=N_RING).astype(np.float32)
    rz = rng.uniform(-55.0, 85.0, size=N_RING).astype(np.float32)
    ry = np.clip(rng.normal(0.0, 1.2, size=N_RING), -3.0, 3.0).astype(np.float32)
    rr = (0.20 + 0.72 * np.power(rng.uniform(0.0, 1.0, size=N_RING), 2.6)).astype(np.float32)

    # Ejecta initial velocity vectors radiating out of (0, 0, 10)
    phi = rng.uniform(0.0, 6.28, size=N_EJ).astype(np.float32)
    elev = rng.uniform(0.18, 1.15, size=N_EJ).astype(np.float32)
    spd = rng.uniform(2.5, 16.0, size=N_EJ).astype(np.float32)
    vx = (np.cos(elev) * np.cos(phi) * spd).astype(np.float32)
    vy = (np.sin(elev) * spd * 0.75).astype(np.float32)
    vz = (np.cos(elev) * np.sin(phi) * spd).astype(np.float32)
    er = (0.14 + 0.44 * np.power(rng.uniform(0.0, 1.0, size=N_EJ), 2.3)).astype(np.float32)

    data = {
        "rx": rx, "ry": ry, "rz": rz, "rr": rr,
        "vx": vx, "vy": vy, "vz": vz, "er": er,
        "rot0": rng.uniform(0, 6.28, (N_RING + N_EJ, 3)).astype(np.float32),
        "omega": rng.uniform(-0.8, 0.8, (N_RING + N_EJ, 3)).astype(np.float32),
        "arch": rng.integers(0, 12, size=N_RING + N_EJ, dtype=np.int32),
    }
    _CACHE["impact_field"] = data
    return data


def _get_moon_debris():
    """Glancing icy-moon collision debris streams & Roche tidal rubble clump (SEQ06)."""
    if "moon_debris" in _CACHE:
        return _CACHE["moon_debris"]
    rng = np.random.default_rng(18480101)  # Édouard Roche
    N = 1600
    s = np.where(np.arange(N) < N // 2, -1.0, 1.0).astype(np.float32)
    u = np.power(rng.uniform(0.0, 1.0, size=N), 0.85).astype(np.float32)
    jitter = rng.normal(0.0, 1.0, size=(N, 3)).astype(np.float32)
    rad = (0.24 + 0.92 * np.power(rng.uniform(0.0, 1.0, size=N), 2.4)).astype(np.float32)
    scales = np.stack([rad * 1.1, rad * 0.8, rad * 1.1], axis=1).astype(np.float32)
    rot0 = rng.uniform(0, 6.28, (N, 3)).astype(np.float32)
    omega = rng.uniform(-0.5, 0.5, (N, 3)).astype(np.float32)
    lum = rng.uniform(0.72, 0.98, (N, 1)).astype(np.float32)
    cols = np.clip(np.hstack([lum * 0.96, lum * 0.99, lum * 1.05]), 0.55, 0.99).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"s": s, "u": u, "jitter": jitter, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _CACHE["moon_debris"] = data
    return data


def _get_ring_rain():
    """Local A-ring field + D-ring raining ice/rock grains (SEQ09 & SEQ10)."""
    if "ring_rain" in _CACHE:
        return _CACHE["ring_rain"]
    rng = np.random.default_rng(20170426)  # Cassini Grand Finale first dive!
    N = 1500
    x = rng.uniform(-65.0, 65.0, size=N).astype(np.float32)
    y = rng.uniform(-25.0, 35.0, size=N).astype(np.float32)
    z = rng.uniform(-50.0, 110.0, size=N).astype(np.float32)
    rad = (0.14 + 0.58 * np.power(rng.uniform(0.0, 1.0, size=N), 2.7)).astype(np.float32)
    scales = np.stack([rad, rad * 0.8, rad], axis=1).astype(np.float32)
    rot0 = rng.uniform(0, 6.28, (N, 3)).astype(np.float32)
    omega = rng.uniform(-0.4, 0.4, (N, 3)).astype(np.float32)
    is_rock = rng.uniform(0, 1, size=(N, 1)) < 0.25
    lum = rng.uniform(0.65, 0.96, (N, 1)).astype(np.float32)
    cols = np.where(is_rock, np.hstack([lum * 0.62, lum * 0.56, lum * 0.50]),
                             np.hstack([lum * 0.95, lum * 0.99, lum * 1.06])).astype(np.float32)
    arch = rng.integers(0, 12, size=N, dtype=np.int32)
    data = {"x": x, "y": y, "z": z, "scales": scales, "rot0": rot0, "omega": omega, "cols": cols, "arch": arch}
    _CACHE["ring_rain"] = data
    return data


# ==============================================================================
# PART 3 SEQUENCES (10 SEQUENCES — 00:00.000 -> 06:56.920)
# ==============================================================================

def _render_p3_seq01(fb, ov, t, w, h):
    """
    SEQ01 (00:00.00-00:35.68): Seamless handoff from Part 2 V2's backlit streak ->
    Fly straight THROUGH the streak with sunlit ice flashes -> Pull up showing oblique shearing streak ->
    Reverse time (00:22.36-00:33.60) collapsing scattered debris back into ONE small impact patch!
    """
    a = fb.assets
    sg = _get_streak_grains()
    eq_sun = norm(v3(0.0, 0.045, 0.999))

    if t < 11.56:
        # Seamless handoff from Part 2 V2 end state (6.2, 2.55, 5.5) -> fly STRAIGHT THROUGH the bright streak!
        u = smootherstep(t, 0.0, 11.56)
        cam_pos = v3(lerp(6.2, 0.0, smoothstep(u, 0.0, 0.35)), lerp(2.55, 7.1, u), lerp(5.5, 138.0, u))
        look = v3(lerp(2.0, 0.0, u), lerp(4.4, 7.0, u), cam_pos[2] + 45.0)
        cam = Camera(cam_pos, look, fov_deg=lerp(46.0, 54.0, u))
        fb.render_sky_and_saturn(cam, eq_sun, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK * 0.72)
        fb.render_equinox_ring(cam, plane_y=0.0, mode=2, sun_angle_scale=1.0, shadow_len=120.0, dark_factor=0.11)
        # Foreground ridge from Part 2 recedes smoothly behind us as we climb into the sunlit streak
        if t < 4.5:
            fb.render_mesh(cam, eq_sun, v3(0, 1, 0), a.hero_rock_fridge,
                           mat4_trs(v3(0.0, 0.4, 24.0), (0.1, 0.6, 0.0), (5.8, 3.1, 2.8)),
                           tex=a.ice_tex, tint=(0.35, 0.38, 0.42), rough=0.55, sat_bounce=0.10, ambient=0.02)
        fb.render_occulted_star(cam, eq_sun, color=(1.0, 0.92, 0.78), intensity=4.5, radius_px=9.0)
        fb.render_backlit_streak(cam, streak_y=6.8, streak_z=115.0, streak_len=46.0, intensity=1.25 * (1.0 - 0.55 * smoothstep(t, 6.0, 11.56)))

        pos = np.stack([sg["x"], sg["y"], sg["z"]], axis=1).astype(np.float32)
        rot = (sg["rot0"] + sg["omega"] * t).astype(np.float32)
        fb.render_rock_instances(cam, eq_sun, v3(0, 1, 0), pos, rot, sg["scales"], sg["cols"], sg["arch"], sat_bounce=0.35)
    else:
        # 00:11.56-00:35.68: Pull high above the ring to see the oblique streak shear longer, then REWIND back into 1 tight impact patch!
        u_up = smootherstep(t, 11.56, 22.36)
        u_rev = smootherstep(t, 22.36, 33.40)
        u_hold = smootherstep(t, 33.40, 35.68)

        # Streak length grows longer & shallower during 11.56..22.36, then collapses back to 1 tight point at 33.40!
        stretch = lerp(1.0, 2.4, u_up) * (1.0 - 0.94 * u_rev)
        tilt_ang = lerp(0.45, 0.16, u_up) * (1.0 - u_rev) + 0.85 * u_rev

        cam_pos = v3(lerp(-18.0, 22.0, u_up) - 24.0 * u_rev - 6.0 * u_hold,
                     lerp(42.0, 88.0, u_up) - 52.0 * u_rev - 8.0 * u_hold,
                     lerp(40.0, 20.0, u_up) + 52.0 * u_rev + 6.0 * u_hold)
        look = v3(0.0, 2.0, 115.0)
        cam = Camera(cam_pos, look, fov_deg=48.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, draw_saturn=False, draw_rings=False, sky_gain=SKY_DARK)
        fb.render_equinox_ring(cam, plane_y=0.0, mode=2, sun_angle_scale=1.0, shadow_len=120.0, dark_factor=0.32)

        # Transform the 550 sunlit streak grains dynamically via Keplerian shear / rewind!
        n_s = sg["n_s"]
        x = sg["x"].copy()
        y = sg["y"].copy()
        z = sg["z"].copy()
        u_g = sg["u"]
        x[:n_s] = u_g * 44.0 * stretch
        z[:n_s] = 115.0 + u_g * (36.0 * stretch * tilt_ang)
        y[:n_s] = 1.2 + 5.2 * (1.0 - 0.85 * u_rev) + np.abs(u_g) * 1.4 * (1.0 - u_rev)

        pos = np.stack([x, y, z], axis=1).astype(np.float32)
        rot = (sg["rot0"] + sg["omega"] * (t - 2.0 * u_rev * 12.0)).astype(np.float32)
        fb.render_rock_instances(cam, SUN_DIR, v3(0, 1, 0), pos, rot, sg["scales"], sg["cols"], sg["arch"], sat_bounce=0.45)

        a_rw = fade_env(t, 22.50, 32.80, fi=0.35, fo=0.45)
        if a_rw > 0.01:
            ov.label("Reversing orbital shear", w * 0.5, h * 0.14, size_1080=52, weight="medium", color=COL_MUTED, alpha=a_rw)
        a_imp = fade_env(t, 33.40, 35.60, fi=0.25, fo=0.30)
        if a_imp > 0.01:
            pi = cam.project(v3(0.0, 2.0, 115.0), w, h)
            if pi:
                ov.dot((pi[0], pi[1]), r_1080=8.0, color=COL_AMBER, alpha=a_imp)
                ov.label("Impact site", pi[0], pi[1] - 54 * ov.s, size_1080=56, weight="medium", color=COL_WHITE, alpha=a_imp)


def _render_p3_seq02_seq03(fb, ov, t, w, h):
    """
    SEQ02 (00:35.68-01:16.72): 2009-2012 Cassini clouds -> Meteoroid arriving from outside Saturn ->
    Slow-motion impact at 00:55.12 -> Forward (wider/slower) vs backward (tighter/faster) ejecta orbits!
    SEQ03 (01:16.72-01:39.36): Split open a typical water-ice chunk revealing frozen water + 0.1%-2% non-ice!
    """
    a = fb.assets
    imp = _get_impact_field()
    sat_dir = norm(v3(-0.90, -0.08, 0.42))

    if t < 76.72:
        t_hit = 55.20
        if t < t_hit:
            # 00:35.68-00:55.20: Ride in behind a dark rocky meteoroid diving toward the sideways-streaming ring ice!
            u = smootherstep(t, 35.68, t_hit)
            met_pos = v3(lerp(28.0, 0.0, u), lerp(42.0, 0.6, u), lerp(-38.0, 10.0, u))
            cam_pos = met_pos + v3(lerp(6.5, 9.5, u), lerp(4.2, 5.5, u), lerp(-10.5, -14.0, u))
            look = lerp(met_pos + v3(-2.0, -3.0, 6.0), v3(0.0, 0.5, 10.0), u)
            fov = 48.0
            ej_t = 0.0
        else:
            # 00:55.20-01:16.72: Slow-motion impact ejecta rising out of ring plane -> shearing into a long bright streak!
            dt_e = t - t_hit
            ej_t = 0.25 * dt_e + 0.045 * (dt_e ** 1.65)
            u_pull = smootherstep(t, 58.0, 76.72)
            ang = lerp(0.55, -0.45, u_pull)
            rad = lerp(18.0, 62.0, u_pull)
            cam_pos = v3(rad * math.sin(ang), lerp(6.5, 36.0, u_pull), 10.0 - rad * math.cos(ang))
            look = v3(0.0, lerp(1.5, 3.0, u_pull), 10.0)
            fov = lerp(48.0, 52.0, u_pull)
            met_pos = None

        cam = Camera(cam_pos, look, fov_deg=fov)
        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-2600, -180, 1200), sat_radius=1100.0, sat_rot=1.45,
                                 draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)

        # Sideways-moving ring ice below
        n_r = len(imp["rx"])
        rx = ((imp["rx"] + 4.8 * (t - 35.68) + 70.0) % 140.0) - 70.0
        pos_r = np.stack([rx, imp["ry"], imp["rz"]], axis=1).astype(np.float32)
        sc_r = np.stack([imp["rr"], imp["rr"] * 0.7, imp["rr"]], axis=1).astype(np.float32)
        col_r = np.tile(np.array([[0.86, 0.90, 0.96]], dtype=np.float32), (n_r, 1))

        if ej_t > 0.001:
            # Ejecta spray: grains knocked forward shear slower/wider (+z), backward shear faster/tighter (-z)!
            ex = imp["vx"] * ej_t
            ey = imp["vy"] * ej_t - 0.14 * (ej_t ** 1.6)
            # Orbital shear stretches ejecta along X depending on radial offset ez!
            ez = 10.0 + imp["vz"] * ej_t
            ex = ex - 0.16 * (ez - 10.0) * ej_t
            pos_e = np.stack([ex, np.maximum(-1.5, ey), ez], axis=1).astype(np.float32)
            sc_e = np.stack([imp["er"], imp["er"] * 0.8, imp["er"]], axis=1).astype(np.float32)
            col_e = np.tile(np.array([[0.99, 0.96, 0.90]], dtype=np.float32), (len(ex), 1))
            pos_all = np.vstack([pos_r, pos_e])
            sc_all = np.vstack([sc_r, sc_e])
            col_all = np.vstack([col_r, col_e])
            rot_all = (imp["rot0"] + imp["omega"] * t).astype(np.float32)
            fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_all, rot_all, sc_all, col_all, imp["arch"], sat_bounce=0.52)
        else:
            rot_r = (imp["rot0"][:n_r] + imp["omega"][:n_r] * t).astype(np.float32)
            fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_r, rot_r, sc_r, col_r, imp["arch"][:n_r], sat_bounce=0.52)

        if met_pos is not None:
            # Dark rocky visitor from outside Saturn's system (matte dark charcoal/brownish rock!)
            fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock_right,
                           mat4_trs(met_pos, (0.4 + 1.8 * t, 0.9 + 2.2 * t, 0.2), (1.15, 0.95, 1.05)),
                           tint=(0.34, 0.30, 0.27), metal=0.08, rough=0.90, sat_bounce=0.25)

        a_yr = fade_env(t, 36.0, 41.2, fi=0.35, fo=0.45)
        if a_yr > 0.01:
            ov.label("2009–2012", w * 0.5, h * 0.14, size_1080=62, weight="medium", color=COL_WHITE, alpha=a_yr)
        a_fwd = fade_env(t, 61.5, 67.4, fi=0.35, fo=0.40)
        if a_fwd > 0.01:
            ov.label("Knocked forward: wider, slower orbit", w * 0.5, h * 0.86, size_1080=52, weight="medium", color=COL_WHITE, alpha=a_fwd)
        a_bwd = fade_env(t, 67.6, 72.2, fi=0.35, fo=0.40)
        if a_bwd > 0.01:
            ov.label("Knocked backward: tighter, faster orbit", w * 0.5, h * 0.86, size_1080=52, weight="medium", color=COL_WHITE, alpha=a_bwd)
    else:
        # SEQ03 (01:16.72-01:39.36): Split open a hero water-ice boulder revealing pure frozen water + 0.1%-2% dust!
        u = (t - 76.72) / (99.36 - 76.72)
        u_split = smootherstep(t, 81.84, 87.50)
        ang = lerp(-0.55, 0.85, u)
        rad = lerp(11.5, 8.8, smoothstep(u, 0.0, 0.5))
        cam_pos = v3(rad * math.sin(ang), lerp(2.2, 0.8, u), -rad * math.cos(ang))
        cam = Camera(cam_pos, v3(0.0, 0.0, 0.0), fov_deg=42.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-2200, -180, 1400), sat_radius=1100.0, sat_rot=1.50,
                                 draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)
        # Two halves smoothly separating to reveal bright crystalline water-ice interior!
        sep = 1.65 * u_split
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock,
                       mat4_trs(v3(-sep, 0.0, 0.0), (0.3 + 0.12 * t, 0.5 + 0.15 * u_split, 0.1), (1.85, 1.75, 1.55)),
                       tex=a.ice_tex, tint=(0.98, 1.00, 1.05), rough=0.36, sat_bounce=0.65)
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.hero_rock_right,
                       mat4_trs(v3(+sep, 0.0, 0.0), (0.3 - 0.10 * t, 2.1 - 0.15 * u_split, -0.1), (1.75, 1.70, 1.50)),
                       tex=a.ice_tex, tint=(0.94, 0.99, 1.05), rough=0.38, sat_bounce=0.65)
        # Tiny dark non-ice dust specks floating cleanly inside the split gap (representing 0.1%-2% volume!)
        if u_split > 0.05:
            rng_sp = np.random.default_rng(102)
            ns = 85
            sp_pos = np.stack([
                rng_sp.normal(0.0, 0.75 * u_split, ns),
                rng_sp.normal(0.0, 1.15, ns),
                rng_sp.normal(0.0, 0.95, ns),
            ], axis=1).astype(np.float32)
            sp_r = rng_sp.uniform(0.03, 0.09, (ns, 3)).astype(np.float32)
            # Only ~6% are dark rocky specks, 94% are bright pure ice grains!
            is_dk = rng_sp.uniform(0, 1, (ns, 1)) < 0.08
            sp_col = np.where(is_dk, np.array([[0.32, 0.26, 0.22]]), np.array([[0.96, 0.99, 1.0]])).astype(np.float32)
            fb.render_rock_instances(cam, SUN_DIR, sat_dir, sp_pos, rng_sp.uniform(0, 6.28, (ns, 3)).astype(np.float32),
                                     sp_r, sp_col, rng_sp.integers(0, 12, ns, dtype=np.int32), sat_bounce=0.4)

        a_pct = fade_env(t, 88.50, 96.50, fi=0.40, fo=0.45)
        if a_pct > 0.01:
            ov.label("Non-ice material: 0.1%–2%", w * 0.5, h * 0.86, size_1080=64, weight="medium", color=COL_WHITE, alpha=a_pct)


def _render_p3_seq04_seq05(fb, ov, t, w, h):
    """
    SEQ04 (01:39.36-02:23.04): Cassini Cosmic Dust Analyzer target impact -> local vs visitor dust -> 2023 estimate (100-400M yrs)!
    SEQ05 (02:23.04-02:56.04): Impact vaporization -> cooling nanograins -> Saturn magnetic field sweeping charged dust OUT!
    """
    a = fb.assets
    sat_dir = norm(v3(-0.85, -0.10, 0.52))

    if t < 143.04:
        # SEQ04: Cassini CDA dust impact + local vs angled interplanetary visitor streams
        u = (t - 99.36) / (143.04 - 99.36)
        u_close = smootherstep(t, 99.36, 108.0) * (1.0 - smootherstep(t, 114.0, 121.0))
        ang = lerp(-0.85, 0.95, u)
        rad = lerp(12.5, 7.2, u_close) + 14.0 * smoothstep(t, 118.0, 143.04)
        cam_pos = v3(rad * math.sin(ang), lerp(3.0, 1.2, u_close) + 4.5 * smoothstep(t, 120.0, 143.04), -rad * math.cos(ang))
        cam = Camera(cam_pos, v3(0.0, 0.2, 0.0), fov_deg=44.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-1600, -240, 2200), sat_radius=950.0, sat_rot=1.55 + 0.005 * t,
                                 draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK, ring_half_thick=0.0018, ring_alpha_scale=0.92)
        fb.render_mesh(cam, SUN_DIR, sat_dir, a.cassini, mat4_trs(v3(0, 0, 0), (0.14, -0.4 + 0.08 * (t - 99.36), 0.10), 3.0),
                       double_sided=True, sat_bounce=0.65)

        # Dust streams: slow pale local dust drifting horizontally + fast angled warm-amber interplanetary visitors!
        rng_d = np.random.default_rng(20230512)
        n_loc, n_vis = 240, 80
        lx = ((rng_d.uniform(-35, 35, n_loc) + 2.2 * (t - 99.36) + 35) % 70) - 35
        ly = rng_d.uniform(-14, 14, n_loc)
        lz = rng_d.uniform(-25, 25, n_loc)
        vx = ((rng_d.uniform(-35, 35, n_vis) - 9.5 * (t - 99.36) + 35) % 70) - 35
        vy = ((rng_d.uniform(-18, 18, n_vis) - 5.2 * (t - 99.36) + 18) % 36) - 18
        vz = rng_d.uniform(-20, 20, n_vis)
        pos_d = np.vstack([np.stack([lx, ly, lz], axis=1), np.stack([vx, vy, vz], axis=1)]).astype(np.float32)
        sc_d = np.full((n_loc + n_vis, 3), 0.09, dtype=np.float32)
        col_d = np.vstack([
            np.tile(np.array([[0.78, 0.86, 0.96]], dtype=np.float32), (n_loc, 1)),
            np.tile(np.array([[1.00, 0.80, 0.45]], dtype=np.float32), (n_vis, 1)),
        ])
        fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_d, rng_d.uniform(0, 6.28, (n_loc + n_vis, 3)).astype(np.float32),
                                 sc_d, col_d, rng_d.integers(0, 12, n_loc + n_vis, dtype=np.int32), sat_bounce=0.4)

        # Ionized plasma flash right on Cassini's dust target at 01:44.50 (t=104.5s)!
        if 104.2 < t < 109.5:
            p_flash = math.exp(-abs(t - 104.8) * 1.4)
            fb.render_occulted_star(cam, norm(v3(0.8, 0.4, 0.2) - cam_pos), color=(0.65, 0.88, 1.0), intensity=4.2 * p_flash, radius_px=5.5)

        a_est = fade_env(t, 129.30, 137.00, fi=0.40, fo=0.45)
        if a_est > 0.01:
            ov.label("2023 estimate: 100–400 million years", w * 0.5, h * 0.85, size_1080=62, weight="medium", color=COL_WHITE, alpha=a_est)
        a_dino = fade_env(t, 137.20, 142.60, fi=0.35, fo=0.45)
        if a_dino > 0.01:
            ov.label("Young end: dinosaurs already on Earth", w * 0.5, h * 0.85, size_1080=56, weight="medium", color=COL_WHITE, alpha=a_dino)
    else:
        # SEQ05 (02:23.04-02:56.04): Impact vaporizes incoming rock -> condenses into charged nanograins -> swept OUT of rings!
        u = (t - 143.04) / (176.04 - 143.04)
        u_vap = smootherstep(t, 148.5, 155.5)
        u_lift = smootherstep(t, 158.0, 171.0)
        ang = lerp(-0.55, 0.65, u)
        rad = lerp(24.0, 48.0, u)
        cam_pos = v3(rad * math.sin(ang), lerp(7.0, 22.0, u), -rad * math.cos(ang))
        cam = Camera(cam_pos, v3(0.0, lerp(1.5, 8.5, u_lift), 0.0), fov_deg=48.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-2200, -180, 1200), sat_radius=1100.0, sat_rot=1.60,
                                 draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)
        # Clean bright ice ring field staying flat below
        imp = _get_impact_field()
        n_r = len(imp["rx"])
        rx = ((imp["rx"] + 2.5 * (t - 143.0) + 70.0) % 140.0) - 70.0
        pos_r = np.stack([rx, imp["ry"] * 0.8, imp["rz"] - 10.0], axis=1).astype(np.float32)
        sc_r = np.stack([imp["rr"], imp["rr"] * 0.65, imp["rr"]], axis=1).astype(np.float32)
        col_r = np.tile(np.array([[0.88, 0.93, 0.99]], dtype=np.float32), (n_r, 1))

        # Expanding vapor -> condensed charged dust particles lifting out along curved magnetic arcs!
        rng_v = np.random.default_rng(202412)
        nv = 380
        vp = rng_v.uniform(0, 6.28, nv).astype(np.float32)
        vr = rng_v.uniform(0.3, 1.0, nv).astype(np.float32)
        exp_r = 1.2 + 12.0 * u_vap + 16.0 * u_lift
        vx = np.cos(vp) * vr * exp_r - 18.0 * (u_lift ** 1.5)
        vy = 0.5 + rng_v.uniform(0.5, 4.5, nv) * u_vap + (16.0 + 14.0 * vr) * (u_lift ** 1.35)
        vz = np.sin(vp) * vr * exp_r
        pos_v = np.stack([vx, vy, vz], axis=1).astype(np.float32)
        sc_v = np.full((nv, 3), 0.14 + 0.10 * (1.0 - u_lift), dtype=np.float32)
        # Transitions from warm glowing vapor orange-white -> cool ionized blue-white charged dust lifting away!
        cr_v = lerp(1.00, 0.62, u_lift)
        cg_v = lerp(0.76, 0.84, u_lift)
        cb_v = lerp(0.42, 1.00, u_lift)
        col_v = np.tile(np.array([[cr_v, cg_v, cb_v]], dtype=np.float32), (nv, 1))

        pos_all = np.vstack([pos_r, pos_v])
        sc_all = np.vstack([sc_r, sc_v])
        col_all = np.vstack([col_r, col_v])
        rot_all = rng_v.uniform(0, 6.28, (n_r + nv, 3)).astype(np.float32)
        fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_all, rot_all, sc_all, col_all,
                                 rng_v.integers(0, 12, n_r + nv, dtype=np.int32), sat_bounce=0.50)

        # Hot impact flash peaking at t=149.8s
        if 148.0 < t < 154.5:
            fl = math.exp(-abs(t - 150.2) * 0.95)
            fb.render_occulted_star(cam, norm(v3(0.0, 1.2, 0.0) - cam_pos), color=(1.0, 0.82, 0.50), intensity=5.2 * fl, radius_px=8.5)

        a_mag = fade_env(t, 160.8, 167.2, fi=0.40, fo=0.45)
        if a_mag > 0.01:
            ov.label("Charged dust swept out of the rings", w * 0.5, h * 0.86, size_1080=54, weight="medium", color=COL_WHITE, alpha=a_mag)


def _render_p3_seq06(fb, ov, t, w, h):
    """
    SEQ06 (02:56.04-04:07.88): Two ancient icy moons approach -> Glancing collision tears icy mantles while rocky cores miss ->
    Ride ice-rich debris stream down toward Saturn -> Tidal stretching inside Saturn's Roche limit!
    """
    a = fb.assets
    md = _get_moon_debris()
    sat_dir = norm(v3(-0.75, -0.05, 0.66))

    if t < 211.00:
        # 02:56.04-03:31.00: Two proto-moons approach & glancing collision (contact at t=198.5s)!
        t_col = 198.50
        u_app = smootherstep(t, 182.0, t_col)
        dt_c = max(0.0, t - t_col)
        u_post = smootherstep(t, t_col, 211.0)

        # Glancing offset trajectories (offset in Y/Z so icy outer mantles tear past each other while rocky cores survive!)
        if t < t_col:
            m1_pos = v3(lerp(-42.0, -7.2, u_app), lerp(6.8, 4.4, u_app), lerp(-6.0, 0.0, u_app))
            m2_pos = v3(lerp(+42.0, +7.2, u_app), lerp(-6.8, -4.4, u_app), lerp(+6.0, 0.0, u_app))
        else:
            m1_pos = v3(-7.2 + dt_c * 2.2, 4.4 + dt_c * 0.35, dt_c * 0.5)
            m2_pos = v3(+7.2 - dt_c * 2.2, -4.4 - dt_c * 0.35, -dt_c * 0.5)

        u_cam = (t - 176.04) / (211.00 - 176.04)
        ang = lerp(-0.35, 0.45, u_cam)
        rad = lerp(74.0, 56.0, smoothstep(u_cam, 0.0, 0.5)) + 24.0 * u_post
        cam_pos = v3(rad * math.sin(ang), lerp(18.0, 8.0, smoothstep(u_cam, 0.0, 0.5)) + 16.0 * u_post, -rad * math.cos(ang))
        cam = Camera(cam_pos, v3(0.0, 0.0, 0.0), fov_deg=46.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-2600, -320, 2200), sat_radius=1050.0, sat_rot=1.65,
                                 draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)

        # Render the two icy proto-moons (using Mimas icy texture for outer icy mantle + darker rocky inner core!)
        if a.sphere_uv is not None and a.mimas_tex is not None:
            fb.render_mesh(cam, SUN_DIR, sat_dir, a.sphere_uv,
                           mat4_trs(m1_pos, (0.2, 0.6 + 0.15 * t, 0.1), 8.2),
                           tex=a.mimas_tex, tint=(0.94, 0.97, 1.02), metal=0.02, rough=0.72, sat_bounce=0.25)
            fb.render_mesh(cam, SUN_DIR, sat_dir, a.sphere_uv,
                           mat4_trs(m2_pos, (-0.1, 2.2 - 0.14 * t, 0.2), 7.6),
                           tex=a.mimas_tex, tint=(0.90, 0.94, 1.00), metal=0.02, rough=0.74, sat_bounce=0.25)

        # Long luminous streams of pure icy debris peeling away from the glancing collision!
        if dt_c > 0.05:
            s = md["s"]
            u_d = md["u"]
            jit = md["jitter"]
            spread = 1.0 + 3.4 * u_post
            # S-shaped tidal ribbon peeling cleanly off both moons
            px = s * (u_d * 34.0 * u_post) + jit[:, 0] * (1.2 + 2.4 * u_d * spread)
            py = s * (3.6 * (1.0 - 0.5 * u_d)) + jit[:, 1] * (1.0 + 1.8 * u_d * u_post)
            pz = s * (u_d * 18.0 * u_post) + jit[:, 2] * (1.2 + 2.2 * u_d * spread)
            pos_d = np.stack([px, py, pz], axis=1).astype(np.float32)
            rot_d = (md["rot0"] + md["omega"] * t).astype(np.float32)
            fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_d, rot_d, md["scales"], md["cols"], md["arch"], sat_bounce=0.55)
            # Subtle warm collision contact gleam fading quickly
            gl = math.exp(-dt_c * 0.85)
            if gl > 0.05:
                fb.render_occulted_star(cam, norm(v3(0, 0, 0) - cam_pos), color=(1.0, 0.90, 0.72), intensity=4.5 * gl, radius_px=8.0)

        a_sim = fade_env(t, 188.6, 194.0, fi=0.35, fo=0.45)
        if a_sim > 0.01:
            ov.label("Computer simulation: icy moon collision", w * 0.5, h * 0.14, size_1080=52, weight="medium", color=COL_MUTED, alpha=a_sim)
    else:
        # 03:31.00-04:07.88: Ride ice-rich debris stream down close to Saturn -> Tidal disruption (Roche limit)!
        u = (t - 211.00) / (247.88 - 211.00)
        u_roche = smootherstep(t, 224.0, 244.0)
        cam_pos = v3(lerp(36.0, 12.0, u), lerp(24.0, 10.0, u), lerp(-58.0, -34.0, u))
        look = v3(lerp(-8.0, -14.0, u), 0.0, lerp(10.0, 4.0, u))
        cam = Camera(cam_pos, look, fov_deg=48.0)

        # Massive Saturn looming close on the left (-X), exerting strong differential tidal gravity!
        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-1150.0, -140.0, 480.0), sat_radius=950.0, sat_rot=1.70 + 0.008 * t,
                                 draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)

        # Loosely bound icy clump trying to gather, then stretched/torn apart along the radial axis toward Saturn (-X)!
        u_d = md["u"]
        jit = md["jitter"]
        # Radial tidal stretch factor grows dramatically inside Roche zone!
        rad_stretch = 4.5 + 32.0 * u_roche
        perp_squeeze = 5.5 * (1.0 - 0.58 * u_roche)
        px = jit[:, 0] * rad_stretch - 6.0 * u_roche
        py = jit[:, 1] * perp_squeeze * 0.45
        pz = jit[:, 2] * perp_squeeze - 0.35 * px * u_roche
        pos_t = np.stack([px, py, pz], axis=1).astype(np.float32)
        rot_t = (md["rot0"] + md["omega"] * (t * 1.6)).astype(np.float32)
        fb.render_rock_instances(cam, SUN_DIR, norm(v3(-1, 0, 0)), pos_t, rot_t, md["scales"] * 0.85, md["cols"], md["arch"], sat_bounce=0.65)

        a_tide = fade_env(t, 225.0, 236.5, fi=0.40, fo=0.45)
        if a_tide > 0.01:
            ov.label("Tidal forces tear loose clumps apart", w * 0.5, h * 0.86, size_1080=56, weight="medium", color=COL_WHITE, alpha=a_tide)


def _render_p3_seq07_seq08(fb, ov, t, w, h):
    """
    SEQ07 (04:07.88-04:47.52): Translucent C ring over Saturn's golden clouds -> Fine seismology ripples ->
    Dive between crests into Saturn's deep shifting interior!
    SEQ08 (04:47.52-05:20.44): Saturn's true day (~10h 33m) -> Diffuse 60%-diameter core with NO sharp boundary!
    """
    sat_radius = 1000.0
    sat_center = v3(0.0, 0.0, 0.0)

    if t < 267.52:
        # 04:07.88-04:27.52: Sunlit side! Glide over translucent C ring looking THROUGH fine ripples onto Saturn's sunlit golden cloud bands!
        u = (t - 247.88) / (267.52 - 247.88)
        ang = lerp(0.55, 1.05, u)
        rad = lerp(1880.0, 1580.0, u)
        cam_pos = v3(rad * math.sin(ang), lerp(760.0, 520.0, u), rad * math.cos(ang))
        look = v3(lerp(360.0, 240.0, u), lerp(-160.0, -120.0, u), lerp(320.0, 220.0, u))
        cam = Camera(cam_pos, look, fov_deg=48.0)
        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=1.80 + 0.012 * t,
                                 draw_saturn=True, draw_rings=False, sky_gain=SKY_DARK)
        # Engine v1.0.4 translucent C-ring seismology ripples!
        fb.render_c_ring_ripples(cam, sat_center, sat_radius, SUN_DIR, phase_t=t - 247.88, alpha_scale=0.90)

        a_c = fade_env(t, 248.2, 254.0, fi=0.35, fo=0.45)
        if a_c > 0.01:
            ov.label("C ring", w * 0.5, h * 0.14, size_1080=68, weight="medium", color=COL_WHITE, alpha=a_c)
    else:
        # 04:27.52-05:20.44: Pull to wide cutaway orbit showing Saturn's internal mass oscillations + 10h 33m rotation + diffuse 60% core!
        u_all = (t - 267.52) / (320.44 - 267.52)
        u_rev = smootherstep(t, 270.0, 276.0)
        u_core = smootherstep(t, 304.0, 311.0)
        ang = lerp(-0.18, 0.52, u_all)
        dist = lerp(2650.0, 3150.0, smoothstep(u_all, 0.0, 0.35)) - 380.0 * u_core
        cam_y = lerp(620.0, 420.0, u_all)
        cam_pos = v3(dist * math.sin(ang), cam_y, -dist * math.cos(ang))
        cam = Camera(cam_pos, v3(0.0, 0.0, 0.0), fov_deg=46.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=1.90 + 0.06 * (t - 267.52),
                                 draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
                                 ring_half_thick=0.0018, ring_alpha_scale=0.88)
        fb.render_c_ring_ripples(cam, sat_center, sat_radius, SUN_DIR, phase_t=t - 247.88, alpha_scale=0.85)
        # Engine v1.0.4 volumetric Saturn deep interior & diffuse 60% core!
        fb.render_saturn_cutaway(cam, sat_center, sat_radius, phase_t=t - 267.52, reveal_u=u_rev, core_u=u_core)

        a_day = fade_env(t, 297.5, 303.2, fi=0.35, fo=0.45)
        if a_day > 0.01:
            ov.label("Saturn's day: ~10 hours 33 minutes", w * 0.5, h * 0.86, size_1080=62, weight="medium", color=COL_WHITE, alpha=a_day)
        a_core = fade_env(t, 307.5, 319.8, fi=0.40, fo=0.45)
        if a_core > 0.01:
            p_l = cam.project(v3(-600.0, 0.0, 0.0), w, h)
            p_r = cam.project(v3(+600.0, 0.0, 0.0), w, h)
            if p_l and p_r:
                ov.measure_span((p_l[0], p_l[1]), (p_r[0], p_r[1]), "Diffuse core: ~60% of diameter",
                                subtext="No sharp boundary", alpha=a_core, color=COL_AMBER, offset_y_1080=-60,
                                progress=smoothstep(t, 307.5, 309.0))


def _render_p3_seq09(fb, ov, t, w, h):
    """
    SEQ09 (05:20.51-06:03.84): April 2017 Cassini Grand Finale Dive between D ring and Saturn!
    Big white radio dish pitched forward -> Steady hiss + few crisp dust pops -> Ring rain into Saturn's atmosphere!
    """
    a = fb.assets
    rr = _get_ring_rain()
    sat_radius = 1200.0
    sat_center = v3(-1245.0, -280.0, 420.0)  # Saturn's glowing horizon looming close on the left!
    sat_dir = norm(sat_center)

    u = (t - 320.51) / (363.84 - 320.51)
    # Cassini diving fast downward through the narrow D-ring gap with big radio dish angled forward (+Y/+Z shield attitude!)
    cass_pos = v3(lerp(4.0, -6.0, u), lerp(10.0, -14.0, u), lerp(-4.0, 26.0, u))
    dish_pitch = smootherstep(t, 325.8, 330.0)
    cass_rot = (lerp(0.15, -0.78, dish_pitch), -0.35 + 0.12 * u, 0.18)

    # Dynamic tracking camera sweeping around Cassini's dish during the pops, then widening for ring rain!
    u_rain = smootherstep(t, 341.3, 363.84)
    ang = lerp(-0.65, 0.72, u)
    rad = lerp(11.0, 9.2, smoothstep(u, 0.0, 0.45)) + 16.0 * u_rain
    cam_pos = cass_pos + v3(rad * math.sin(ang), lerp(3.5, 1.8, smoothstep(u, 0.0, 0.45)) + 5.5 * u_rain, -rad * math.cos(ang))
    look = cass_pos + v3(-4.0 * u_rain, -1.5 * u_rain, 2.0)
    cam = Camera(cam_pos, look, fov_deg=lerp(45.0, 52.0, u_rain))

    fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=2.05 + 0.01 * t,
                             draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
                             ring_half_thick=0.0012, ring_alpha_scale=0.72)
    fb.render_mesh(cam, SUN_DIR, sat_dir, a.cassini, mat4_trs(cass_pos, cass_rot, 3.1),
                   double_sided=True, sat_bounce=0.75)

    # Downward-raining fine ice and rock grains streaming from the rings into Saturn's upper atmosphere!
    dt_r = t - 320.51
    rx = ((rr["x"] - 3.6 * dt_r + 65.0) % 130.0) - 65.0
    ry = ((rr["y"] - 4.4 * dt_r + 25.0) % 60.0) - 25.0
    pos_r = np.stack([rx, ry, rr["z"]], axis=1).astype(np.float32)
    rot_r = (rr["rot0"] + rr["omega"] * t).astype(np.float32)
    # Keep density light during the first dive ("just a few little pops"), richer on later ring-rain passes!
    n_vis = int(lerp(240, 1200, u_rain))
    fb.render_rock_instances(cam, SUN_DIR, sat_dir, pos_r[:n_vis], rot_r[:n_vis], rr["scales"][:n_vis] * 0.65,
                             rr["cols"][:n_vis], rr["arch"][:n_vis], sat_bounce=0.60)

    # Sync tiny crisp dust-impact sparkles on Cassini's forward dish right at the 4 audio pops (339.4, 339.9, 340.5, 341.0s)!
    for t_pop in (339.40, 339.92, 340.48, 341.02):
        if abs(t - t_pop) < 0.22:
            fl = math.exp(-abs(t - t_pop) * 14.0)
            fb.render_occulted_star(cam, norm((cass_pos + v3(0.4, 1.2, 0.8)) - cam_pos),
                                    color=(1.0, 0.94, 0.80), intensity=3.8 * fl, radius_px=4.2)

    a_apr = fade_env(t, 320.8, 326.0, fi=0.35, fo=0.45)
    if a_apr > 0.01:
        ov.label("April 2017 — Cassini Grand Finale", w * 0.5, h * 0.14, size_1080=58, weight="medium", color=COL_WHITE, alpha=a_apr)
    a_rain = fade_env(t, 349.8, 356.0, fi=0.40, fo=0.45)
    if a_rain > 0.01:
        ov.label("Ring rain into Saturn's atmosphere", w * 0.5, h * 0.86, size_1080=54, weight="medium", color=COL_WHITE, alpha=a_rain)


def _render_p3_seq10(fb, ov, t, w, h):
    """
    SEQ10 (06:03.84-06:56.92): FULL-CIRCLE FINALE!
    Returns to Part 1's exact two A-ring water-ice chunks (100 ft radial -> 3 hrs -> 220 ft turned) ->
    Pulls high above the entire A ring drawing the radial line from inner edge to outer rim ->
    Curls over 3 hours -> Wraps completely around Saturn over several days to LAP the outside ->
    Fades all highlights away leaving Saturn serene and timeless in deep space!
    """
    a = fb.assets
    sat_radius = 1000.0
    sat_center = v3(0.0, 0.0, 0.0)

    if t < 388.40:
        # 06:03.84-06:28.40: Exact callback to Part 1's two A-ring ice chunks!
        u_in = smootherstep(t, 363.84, 370.50)
        u_3hr = smootherstep(t, 376.00, 384.50)
        # Inner chunk (-X, closer to Saturn) starts straight across (dz=0, sep=100ft), gains ~200ft ahead (+Z)!
        pos_in = v3(-4.8, 0.0, 4.0 + 9.6 * u_3hr)
        pos_out = v3(+4.8, 0.0, 4.0)
        cam_pos = v3(lerp(8.0, 0.0, u_in) + 4.0 * u_3hr, lerp(24.0, 14.0, u_in) + 12.0 * u_3hr, lerp(-18.0, -10.0, u_in) - 8.0 * u_3hr)
        look = 0.5 * (pos_in + pos_out)
        cam = Camera(cam_pos, look, fov_deg=48.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=v3(-1350, -280, 2900), sat_radius=1200.0, sat_rot=2.15 + 0.005 * t,
                                 draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
                                 ring_half_thick=0.0014, ring_alpha_scale=0.88)
        rr = _get_ring_rain()
        z_m = ((rr["z"] - 0.06 * rr["x"] * (t - 363.84) + 50.0) % 160.0) - 50.0
        pos_f = np.stack([rr["x"], rr["y"] * 0.12, z_m], axis=1).astype(np.float32)
        fb.render_rock_instances(cam, SUN_DIR, norm(v3(-0.5, 0, 0.8)), pos_f, (rr["rot0"] + rr["omega"] * t).astype(np.float32),
                                 rr["scales"] * 0.9, rr["cols"], rr["arch"], sat_bounce=0.55)

        fb.render_mesh(cam, SUN_DIR, norm(v3(-0.5, 0, 0.8)), a.hero_rock,
                       mat4_trs(pos_in, (0.3 + 0.18 * t, 0.7 + 0.22 * t, 0.1), (1.75, 1.45, 1.60)),
                       tex=a.ice_tex, tint=(0.98, 1.00, 1.04), rough=0.44, sat_bounce=0.60)
        fb.render_mesh(cam, SUN_DIR, norm(v3(-0.5, 0, 0.8)), a.hero_rock_right,
                       mat4_trs(pos_out, (0.8 - 0.20 * t, 1.3 + 0.25 * t, 0.3), (1.20, 1.08, 1.15)),
                       tex=a.ice_tex, tint=(0.94, 0.98, 1.04), rough=0.48, sat_bounce=0.55)

        a_line = fade_env(t, 370.8, 388.2, fi=0.35, fo=0.40)
        if a_line > 0.01:
            p0 = cam.project(pos_in + v3(0, 1.5, 0), w, h)
            p1 = cam.project(pos_out + v3(0, 1.2, 0), w, h)
            if p0 and p1:
                dist_ft = int(round(lerp(100, 220, u_3hr)))
                txt = f"Distance: ~{dist_ft} ft"
                sub = "3 hours later" if u_3hr > 0.25 else "Pointed straight at Saturn"
                ov.measure_span((p0[0], p0[1]), (p1[0], p1[1]), txt, subtext=sub,
                                alpha=a_line, color=COL_AMBER, offset_y_1080=-58)
    else:
        # 06:28.40-06:56.92: High planetary view — Radial amber line across the entire A ring curling & lapping Saturn, then fading to serenity!
        u_all = (t - 388.40) / (416.92 - 388.40)
        u_3hr = smootherstep(t, 397.60, 402.72)
        u_days = smootherstep(t, 402.72, 408.80)
        u_fade_hl = 1.0 - smootherstep(t, 408.87, 410.80)

        # Continuous slow sweeping planetary orbit camera (ZERO dead frames all the way to 06:56.92!)
        cam_az = lerp(0.0, 0.58, u_all)
        cam_dist = lerp(4200.0, 5600.0, smootherstep(u_all, 0.0, 0.65)) + 320.0 * smoothstep(u_all, 0.65, 1.0)
        cam_y = lerp(3400.0, 4400.0, smootherstep(u_all, 0.0, 0.55)) - 950.0 * smoothstep(u_all, 0.60, 1.0)
        cam_pos = v3(cam_dist * math.sin(cam_az), cam_y, -cam_dist * math.cos(cam_az))
        cam = Camera(cam_pos, v3(0.0, 0.0, 0.0), fov_deg=46.0)

        fb.render_sky_and_saturn(cam, SUN_DIR, sat_center=sat_center, sat_radius=sat_radius, sat_rot=2.20 + 0.04 * (t - 388.4),
                                 draw_saturn=True, draw_rings=True, sky_gain=SKY_DARK,
                                 ring_half_thick=0.0020, ring_alpha_scale=0.96)

        # Keplerian A-ring differential shear spiral: r in [2.025 .. 2.270] Rs!
        # Omega(r) ~ r^(-3/2). At t_days=0 -> straight radial line. At u_3hr -> begins curling. At u_days=1 -> inner end laps outer end (> 2*pi difference)!
        a_hl = fade_env(t, 389.0, 411.0, fi=0.45, fo=0.0) * u_fade_hl
        if a_hl > 0.01:
            r_in, r_out = 2025.0, 2270.0
            # Total phase shear difference between inner & outer edge: 0 -> 0.55 rad (3 hrs) -> 2*pi + 0.45 rad (several days, lapping!)
            delta_phi = 0.55 * u_3hr + (2.0 * math.pi + 0.35) * u_days
            base_phi = 0.35 * u_3hr + 1.85 * u_days
            n_pts = 180
            pts = []
            for k in range(n_pts):
                uk = k / float(n_pts - 1)  # 0 = inner edge, 1 = outer rim
                rk = lerp(r_in, r_out, uk)
                # True Keplerian r^(-3/2) normalized shear curve
                om_norm = ((rk / r_out) ** -1.5 - 1.0) / ((r_in / r_out) ** -1.5 - 1.0)
                phi = base_phi + om_norm * delta_phi
                pp = cam.project(v3(rk * math.sin(phi), 0.0, -rk * math.cos(phi)), w, h)
                if pp:
                    pts.append((pp[0], pp[1]))
            for k in range(len(pts) - 1):
                ov.line(pts[k], pts[k+1], color=COL_AMBER, alpha=a_hl * 0.94, width_1080=4.2)
            if pts:
                ov.dot(pts[0], r_1080=8.0, color=COL_WHITE, alpha=a_hl)
                ov.dot(pts[-1], r_1080=7.0, color=COL_AMBER, alpha=a_hl)

        a_3h = fade_env(t, 398.0, 402.5, fi=0.30, fo=0.35)
        if a_3h > 0.01:
            ov.label("3 hours later", w * 0.5, h * 0.87, size_1080=58, weight="medium", color=COL_WHITE, alpha=a_3h)
        a_days = fade_env(t, 403.0, 408.8, fi=0.30, fo=0.40)
        if a_days > 0.01:
            ov.label("A few days later: inner edge laps the outer rim", w * 0.5, h * 0.87, size_1080=52, weight="medium", color=COL_WHITE, alpha=a_days)


def render_frame(t_sec, width=1920, height=None):
    if height is None:
        height = width * 9 // 16
    t = clamp(float(t_sec), 0.0, DURATION_SEC)
    fb = FrameBuffer(width, height)
    ov = Overlay(width, height)

    if t < 35.68:
        _render_p3_seq01(fb, ov, t, width, height)
    elif t < 99.36:
        _render_p3_seq02_seq03(fb, ov, t, width, height)
    elif t < 176.04:
        _render_p3_seq04_seq05(fb, ov, t, width, height)
    elif t < 247.88:
        _render_p3_seq06(fb, ov, t, width, height)
    elif t < 320.44:
        _render_p3_seq07_seq08(fb, ov, t, width, height)
    elif t < 363.84:
        _render_p3_seq09(fb, ov, t, width, height)
    else:
        _render_p3_seq10(fb, ov, t, width, height)

    rgb = fb.finalize(exposure=1.06, bloom_strength=0.15, vignette=0.20)
    rgb = ov.composite(rgb)
    return rgb
