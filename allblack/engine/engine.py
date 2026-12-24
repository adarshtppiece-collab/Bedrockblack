"""ALLBLACK Reusable 3D Space Rendering Engine (v1.0.0)."""
import os
import math
import ctypes
import numpy as np
import cv2
from PIL import Image

ENGINE_VERSION = "2.0.0"
ASSET_LIB_VERSION = "1.1.0"

_DIR = os.path.dirname(os.path.abspath(__file__))
_ROOT = os.path.dirname(_DIR)
_ASSETS = os.path.join(_ROOT, "assets")
_SO_PATH = os.path.join(_DIR, "space_render.so")

if not os.path.exists(_SO_PATH):
    raise RuntimeError(f"Missing compiled engine {_SO_PATH}. Run: bash allblack/engine/build.sh")

_lib = ctypes.CDLL(_SO_PATH)

_f32p = np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS")
_u8p = np.ctypeslib.ndpointer(dtype=np.uint8, flags="C_CONTIGUOUS")
_i32p = np.ctypeslib.ndpointer(dtype=np.int32, flags="C_CONTIGUOUS")
_opt_f32p = ctypes.c_void_p
_opt_u8p = ctypes.c_void_p

_lib.render_sky_and_saturn.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    _u8p, ctypes.c_int, ctypes.c_int, ctypes.c_float,
    ctypes.c_int, _f32p, ctypes.c_float, ctypes.c_float,
    _f32p, _u8p, ctypes.c_int, ctypes.c_int,
    ctypes.c_int, _u8p, ctypes.c_int,
    ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float,
    ctypes.c_int, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float,
]
_lib.render_sky_and_saturn.restype = None

_lib.render_mesh.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    _f32p, _f32p, ctypes.c_float,
    _f32p, _f32p, _i32p, ctypes.c_int, ctypes.c_int,
    _opt_f32p, _opt_u8p, ctypes.c_int, ctypes.c_int,
    _opt_f32p, _opt_f32p,
    _f32p,
    ctypes.c_float, ctypes.c_float, ctypes.c_float,
    ctypes.c_float, ctypes.c_float,
    ctypes.c_int, ctypes.c_float,
]
_lib.render_mesh.restype = None

_lib.render_rock_instances.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    _f32p, _f32p, ctypes.c_float,
    _f32p, _f32p, _i32p, _i32p, _i32p, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, _i32p, ctypes.c_int,
]
_lib.render_rock_instances.restype = None

_lib.render_occulted_star.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, ctypes.c_float,
    _f32p, ctypes.c_float, ctypes.c_float, ctypes.c_float,
    ctypes.c_float, ctypes.c_float, _opt_f32p,
]
_lib.render_occulted_star.restype = ctypes.c_float

_lib.tonemap_and_grade.argtypes = [
    _f32p, _u8p, ctypes.c_int, ctypes.c_int, ctypes.c_float, ctypes.c_float
]
_lib.tonemap_and_grade.restype = None

_lib.render_propeller_sheet.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    _f32p, ctypes.c_float,
    ctypes.c_float, ctypes.c_float, ctypes.c_float,
    ctypes.c_float, ctypes.c_float,
]
_lib.render_propeller_sheet.restype = None

_lib.render_equinox_ring.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    ctypes.c_float, ctypes.c_int,
    ctypes.c_float, ctypes.c_float, ctypes.c_float,
]
_lib.render_equinox_ring.restype = None

_lib.render_backlit_streak.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_float,
]
_lib.render_backlit_streak.restype = None

_lib.render_c_ring_ripples.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    _f32p, ctypes.c_float, _f32p,
    ctypes.c_float, ctypes.c_float,
]
_lib.render_c_ring_ripples.restype = None

_lib.render_saturn_cutaway.argtypes = [
    _f32p, _f32p, ctypes.c_int, ctypes.c_int,
    _f32p, _f32p, _f32p, _f32p, ctypes.c_float,
    _f32p, ctypes.c_float,
    ctypes.c_float, ctypes.c_float, ctypes.c_float,
]
_lib.render_saturn_cutaway.restype = None




def v3(x, y, z):
    return np.array([x, y, z], dtype=np.float32)

def norm(v):
    n = float(np.linalg.norm(v))
    return (v / n).astype(np.float32) if n > 1e-12 else v3(0.0, 1.0, 0.0)

def lerp(a, b, t):
    return a + (b - a) * t

def clamp(x, lo=0.0, hi=1.0):
    return lo if x < lo else (hi if x > hi else x)

def smoothstep(t, a, b):
    if b <= a:
        return 1.0 if t >= b else 0.0
    u = clamp((t - a) / (b - a), 0.0, 1.0)
    return u * u * (3.0 - 2.0 * u)

def smootherstep(t, a, b):
    if b <= a:
        return 1.0 if t >= b else 0.0
    u = clamp((t - a) / (b - a), 0.0, 1.0)
    return u * u * u * (u * (u * 6.0 - 15.0) + 10.0)

def mat4_trs(pos, rot=(0.0, 0.0, 0.0), scale=(1.0, 1.0, 1.0)):
    """Build 4x4 row-major float32 world transform matrix (T * Rz * Ry * Rx * S)."""
    if isinstance(scale, (int, float)):
        sx = sy = sz = float(scale)
    else:
        sx, sy, sz = float(scale[0]), float(scale[1]), float(scale[2])
    rx, ry, rz = float(rot[0]), float(rot[1]), float(rot[2])
    cx, sxr = math.cos(rx), math.sin(rx)
    cy, syr = math.cos(ry), math.sin(ry)
    cz, szr = math.cos(rz), math.sin(rz)
    r00 = cz * cy
    r01 = cz * syr * sxr - szr * cx
    r02 = cz * syr * cx + szr * sxr
    r10 = szr * cy
    r11 = szr * syr * sxr + cz * cx
    r12 = szr * syr * cx - cz * sxr
    r20 = -syr
    r21 = cy * sxr
    r22 = cy * cx
    M = np.array([
        [r00 * sx, r01 * sy, r02 * sz, float(pos[0])],
        [r10 * sx, r11 * sy, r12 * sz, float(pos[1])],
        [r20 * sx, r21 * sy, r22 * sz, float(pos[2])],
        [0.0, 0.0, 0.0, 1.0],
    ], dtype=np.float32)
    return np.ascontiguousarray(M)


class Camera:
    def __init__(self, pos, target, up=(0.0, 1.0, 0.0), fov_deg=48.0, roll_deg=0.0):
        self.pos = np.asarray(pos, dtype=np.float32)
        self.fwd = norm(np.asarray(target, dtype=np.float32) - self.pos)
        up_v = norm(np.asarray(up, dtype=np.float32))
        if abs(float(np.dot(self.fwd, up_v))) > 0.999:
            up_v = v3(0.0, 0.0, 1.0)
        right = norm(np.cross(self.fwd, up_v))
        up_ortho = norm(np.cross(right, self.fwd))
        if abs(roll_deg) > 1e-4:
            rad = math.radians(roll_deg)
            c, s = math.cos(rad), math.sin(rad)
            r2 = (right * c + up_ortho * s).astype(np.float32)
            u2 = (-right * s + up_ortho * c).astype(np.float32)
            right, up_ortho = r2, u2
        self.right = np.ascontiguousarray(right, dtype=np.float32)
        self.up = np.ascontiguousarray(up_ortho, dtype=np.float32)
        self.fwd = np.ascontiguousarray(self.fwd, dtype=np.float32)
        self.pos = np.ascontiguousarray(self.pos, dtype=np.float32)
        self.fov_deg = float(fov_deg)
        self.tan_half_fov = math.tan(math.radians(self.fov_deg * 0.5))

    def project(self, world_pt, w, h):
        rel = np.asarray(world_pt, dtype=np.float32) - self.pos
        vz = float(np.dot(rel, self.fwd))
        if vz <= 0.05:
            return None
        fy = (0.5 * h) / self.tan_half_fov
        px = 0.5 * w + float(np.dot(rel, self.right)) * fy / vz
        py = 0.5 * h - float(np.dot(rel, self.up)) * fy / vz
        return (px, py, vz)


class AssetLibrary:
    _instance = None

    @classmethod
    def get(cls):
        if cls._instance is None:
            cls._instance = cls()
        return cls._instance

    def __init__(self):
        self.saturn_tex = np.ascontiguousarray(
            np.array(Image.open(os.path.join(_ASSETS, "planets/saturn_albedo.jpg")).convert("RGB"), dtype=np.uint8)
        )
        ring_im = np.array(Image.open(os.path.join(_ASSETS, "planets/saturn_rings_radial.png")).convert("RGBA"), dtype=np.uint8)
        self.ring_tex = np.ascontiguousarray(ring_im[0])  # (W, 4)
        self.sky_tex = np.ascontiguousarray(
            np.array(Image.open(os.path.join(_ASSETS, "skyboxes/starmap_4k.jpg")).convert("RGB"), dtype=np.uint8)
        )
        self.ice_tex = np.ascontiguousarray(
            np.array(Image.open(os.path.join(_ASSETS, "ice/ice_albedo.jpg")).convert("RGB"), dtype=np.uint8)
        )
        self.hero_rock = self._load_npz("ice/hero_rock.npz")
        self.hero_rock_right = self._load_npz("ice/hero_rock_right.npz")
        self.hero_rock_fridge = self._load_npz("ice/hero_rock_fridge.npz")
        self.ring_rocks = self._load_npz("ice/ring_rocks.npz")
        self.cassini = self._load_npz("spacecraft/cassini.npz")
        self.daphnis = self._load_npz("moons/daphnis.npz")
        self.bim_house = self._load_npz("reference/bim_house.npz")
        merc_p = os.path.join(_ASSETS, "planets/mercury_albedo.jpg")
        self.mercury_tex = np.ascontiguousarray(np.array(Image.open(merc_p).convert("RGB"), dtype=np.uint8)) if os.path.isfile(merc_p) else None
        mim_p = os.path.join(_ASSETS, "moons/mimas_albedo.jpg")
        self.mimas_tex = np.ascontiguousarray(np.array(Image.open(mim_p).convert("RGB"), dtype=np.uint8)) if os.path.isfile(mim_p) else None
        sph_p = os.path.join(_ASSETS, "planets/sphere_uv.npz")
        self.sphere_uv = self._load_npz("planets/sphere_uv.npz") if os.path.isfile(sph_p) else None


    def _load_npz(self, rel):
        d = np.load(os.path.join(_ASSETS, rel))
        return {k: np.ascontiguousarray(d[k]) for k in d.files}


# Engine v2.0.0 Unified Water-Ice PBR constants (eliminates smooth plastic-white blowout)
ICE_TINT_HERO = (0.91, 0.94, 0.98)
ICE_TINT_SUB = (0.86, 0.90, 0.96)
ICE_ROUGH_HERO = 0.50

_FB_POOL = {}

class FrameBuffer:
    def __init__(self, w, h):
        self.w = int(w)
        self.h = int(h)
        key = (self.w, self.h)
        if key not in _FB_POOL:
            _FB_POOL[key] = (
                np.zeros((self.h, self.w, 3), dtype=np.float32),
                np.full((self.h, self.w), 1e20, dtype=np.float32),
                np.zeros((self.h, self.w, 3), dtype=np.uint8),
            )
        self.hdr, self.zbuf, self.rgb = _FB_POOL[key]
        self.hdr.fill(0.0)
        self.zbuf.fill(1e20)
        self.assets = AssetLibrary.get()

    def render_sky_and_saturn(
        self, cam, sun_dir, sat_center=(0, 0, -5000), sat_radius=1200.0, sat_rot=0.0,
        draw_saturn=True, draw_rings=True, sky_gain=0.95,
        ring_r_in=1.235, ring_r_out=2.270, ring_half_thick=0.00018, ring_alpha_scale=1.0,
        keeler_detail=False, keeler_r=2.2645, keeler_half_w=0.0009, daphnis_phi=0.0,
        wave_amp=0.00045, wave_k=360.0
    ):
        a = self.assets
        sc = np.ascontiguousarray(sat_center, dtype=np.float32)
        sd = np.ascontiguousarray(norm(sun_dir), dtype=np.float32)
        _lib.render_sky_and_saturn(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd, ctypes.c_float(cam.tan_half_fov),
            a.sky_tex, a.sky_tex.shape[1], a.sky_tex.shape[0], ctypes.c_float(sky_gain),
            1 if draw_saturn else 0, sc, ctypes.c_float(sat_radius), ctypes.c_float(sat_rot),
            sd, a.saturn_tex, a.saturn_tex.shape[1], a.saturn_tex.shape[0],
            1 if draw_rings else 0, a.ring_tex, a.ring_tex.shape[0],
            ctypes.c_float(ring_r_in), ctypes.c_float(ring_r_out),
            ctypes.c_float(ring_half_thick), ctypes.c_float(ring_alpha_scale),
            1 if keeler_detail else 0, ctypes.c_float(keeler_r), ctypes.c_float(keeler_half_w),
            ctypes.c_float(daphnis_phi), ctypes.c_float(wave_amp), ctypes.c_float(wave_k),
        )

    def render_mesh(
        self, cam, sun_dir, sat_dir, mesh_dict, model_mat4,
        tex=None, tint=(1.0, 1.0, 1.0), metal=0.05, rough=0.55,
        sat_bounce=0.55, double_sided=False, ambient=0.04
    ):
        sd = np.ascontiguousarray(norm(sun_dir), dtype=np.float32)
        sbd = np.ascontiguousarray(norm(sat_dir), dtype=np.float32)
        v = mesh_dict["verts"]
        n = mesh_dict["normals"]
        f = mesh_dict["faces"]
        uvs_ptr = mesh_dict["uvs"].ctypes.data if ("uvs" in mesh_dict and tex is not None) else 0
        tex_ptr = tex.ctypes.data if tex is not None else 0
        tw = tex.shape[1] if tex is not None else 0
        th = tex.shape[0] if tex is not None else 0
        vc_ptr = mesh_dict["colors"].ctypes.data if "colors" in mesh_dict else 0
        mr_ptr = mesh_dict["mr"].ctypes.data if "mr" in mesh_dict else 0
        _lib.render_mesh(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd, ctypes.c_float(cam.tan_half_fov),
            sd, sbd, ctypes.c_float(sat_bounce),
            v, n, f, len(v), len(f),
            uvs_ptr, tex_ptr, tw, th,
            vc_ptr, mr_ptr,
            np.ascontiguousarray(model_mat4, dtype=np.float32),
            ctypes.c_float(tint[0]), ctypes.c_float(tint[1]), ctypes.c_float(tint[2]),
            ctypes.c_float(metal), ctypes.c_float(rough),
            1 if double_sided else 0, ctypes.c_float(ambient),
        )

    def render_rock_instances(self, cam, sun_dir, sat_dir, pos, rot, scale, col, arch, sat_bounce=0.5):
        if len(pos) == 0:
            return
        rr = self.assets.ring_rocks
        sd = np.ascontiguousarray(norm(sun_dir), dtype=np.float32)
        sbd = np.ascontiguousarray(norm(sat_dir), dtype=np.float32)
        _lib.render_rock_instances(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd, ctypes.c_float(cam.tan_half_fov),
            sd, sbd, ctypes.c_float(sat_bounce),
            rr["verts"], rr["normals"], rr["faces"], rr["v_offs"], rr["f_offs"], len(rr["v_offs"]) - 1,
            np.ascontiguousarray(pos, dtype=np.float32),
            np.ascontiguousarray(rot, dtype=np.float32),
            np.ascontiguousarray(scale, dtype=np.float32),
            np.ascontiguousarray(col, dtype=np.float32),
            np.ascontiguousarray(arch, dtype=np.int32),
            len(pos),
        )

    def render_occulted_star(self, cam, star_dir, color=(0.86, 0.93, 1.0), intensity=2.8, radius_px=3.2):
        sd = np.ascontiguousarray(norm(star_dir), dtype=np.float32)
        out_xy = np.zeros(2, dtype=np.float32)
        vis = _lib.render_occulted_star(
            self.hdr, self.zbuf, self.w, self.h,
            cam.right, cam.up, cam.fwd, ctypes.c_float(cam.tan_half_fov),
            sd, ctypes.c_float(color[0]), ctypes.c_float(color[1]), ctypes.c_float(color[2]),
            ctypes.c_float(intensity), ctypes.c_float(radius_px * (self.w / 1920.0)),
            out_xy.ctypes.data,
        )
        return float(vis), (float(out_xy[0]), float(out_xy[1]))


    def render_propeller_sheet(self, cam, sun_dir, plane_y=0.0, blade_len=65.0, blade_off_x=6.5, blade_w=4.2, drift_t=0.0, alpha_scale=0.90):
        sd = np.ascontiguousarray(sun_dir, dtype=np.float32)
        _lib.render_propeller_sheet(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd,
            ctypes.c_float(cam.tan_half_fov), sd,
            ctypes.c_float(plane_y), ctypes.c_float(blade_len), ctypes.c_float(blade_off_x),
            ctypes.c_float(blade_w), ctypes.c_float(drift_t), ctypes.c_float(alpha_scale),
        )

    def render_equinox_ring(self, cam, plane_y=0.0, mode=0, sun_angle_scale=1.0, shadow_len=190.0, dark_factor=0.14):
        _lib.render_equinox_ring(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd,
            ctypes.c_float(cam.tan_half_fov),
            ctypes.c_float(plane_y), ctypes.c_int(mode),
            ctypes.c_float(sun_angle_scale), ctypes.c_float(shadow_len), ctypes.c_float(dark_factor),
        )

    def render_backlit_streak(self, cam, streak_y=5.2, streak_z=120.0, streak_len=52.0, intensity=1.15):
        _lib.render_backlit_streak(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd,
            ctypes.c_float(cam.tan_half_fov),
            ctypes.c_float(streak_y), ctypes.c_float(streak_z),
            ctypes.c_float(streak_len), ctypes.c_float(intensity),
        )


    def render_c_ring_ripples(self, cam, sat_center, sat_radius, sun_dir, phase_t=0.0, alpha_scale=0.85):
        sc = np.ascontiguousarray(sat_center, dtype=np.float32)
        sd = np.ascontiguousarray(sun_dir, dtype=np.float32)
        _lib.render_c_ring_ripples(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd,
            ctypes.c_float(cam.tan_half_fov),
            sc, ctypes.c_float(sat_radius), sd,
            ctypes.c_float(phase_t), ctypes.c_float(alpha_scale),
        )

    def render_saturn_cutaway(self, cam, sat_center, sat_radius, phase_t=0.0, reveal_u=1.0, core_u=0.0):
        sc = np.ascontiguousarray(sat_center, dtype=np.float32)
        _lib.render_saturn_cutaway(
            self.hdr, self.zbuf, self.w, self.h,
            cam.pos, cam.right, cam.up, cam.fwd,
            ctypes.c_float(cam.tan_half_fov),
            sc, ctypes.c_float(sat_radius),
            ctypes.c_float(phase_t), ctypes.c_float(reveal_u), ctypes.c_float(core_u),
        )

    def finalize(self, exposure=1.05, bloom_strength=0.14, vignette=0.22):
        # Restrained bright-peak bloom ONLY on genuine highlights > 1.15 HDR radiance
        if bloom_strength > 0.005:
            hi = np.maximum(self.hdr - 1.15, 0.0)
            # Downsample 4x for smooth optical halation
            bw = max(16, self.w // 4)
            bh = max(9, self.h // 4)
            small = cv2.resize(hi, (bw, bh), interpolation=cv2.INTER_AREA)
            blur = cv2.GaussianBlur(small, (0, 0), sigmaX=max(2.0, bw * 0.015))
            up = cv2.resize(blur, (self.w, self.h), interpolation=cv2.INTER_LINEAR)
            self.hdr += up * bloom_strength
        _lib.tonemap_and_grade(
            self.hdr, self.rgb, self.w, self.h,
            ctypes.c_float(exposure), ctypes.c_float(vignette),
        )
        return self.rgb
