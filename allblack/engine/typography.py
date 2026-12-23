"""ALLBLACK Cinematic Typography v2 — Clean, Mobile-First Astrum-Style Documentary Labels."""
import os
import math
from functools import lru_cache
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

_DIR = os.path.dirname(os.path.abspath(__file__))
_FONT_DIR = os.path.join(os.path.dirname(_DIR), "assets", "fonts")

COL_WHITE = (245, 247, 250)
COL_AMBER = (242, 196, 108)
COL_MUTED = (206, 212, 222)
COL_SHADOW = (4, 6, 10)

FONT_MAP = {
    "heavy": "Lato-Heavy.ttf",
    "bold": "Lato-Bold.ttf",
    "semibold": "Lato-Semibold.ttf",
    "medium": "Lato-Medium.ttf",
    "regular": "Lato-Regular.ttf",
}

@lru_cache(maxsize=128)
def get_font(weight, px):
    px = max(12, int(round(px)))
    path = os.path.join(_FONT_DIR, FONT_MAP.get(weight, "Lato-Medium.ttf"))
    if not os.path.exists(path):
        path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    return ImageFont.truetype(path, px)

def smoothstep(t, a, b):
    if b <= a:
        return 1.0 if t >= b else 0.0
    u = max(0.0, min(1.0, (t - a) / (b - a)))
    return u * u * (3.0 - 2.0 * u)

def fade_env(t, t_in, t_out, fi=0.35, fo=0.35):
    if t < t_in or t > t_out:
        return 0.0
    a = smoothstep(t, t_in, t_in + fi) if fi > 0 else 1.0
    b = 1.0 - smoothstep(t, t_out - fo, t_out) if fo > 0 else 1.0
    return max(0.0, min(1.0, a * b))


class Overlay:
    def __init__(self, w, h):
        self.w = int(w)
        self.h = int(h)
        self.s = self.w / 1920.0
        self.img = Image.new("RGBA", (self.w, self.h), (0, 0, 0, 0))
        self.dr = ImageDraw.Draw(self.img)

    def _draw_text_shadow(self, s, x, y, font, anchor, alpha, color):
        if alpha <= 0.01 or not s:
            return
        a255 = int(round(255 * max(0.0, min(1.0, alpha))))
        sw = max(1, int(round(2.4 * self.s)))
        halo = Image.new("RGBA", (self.w, self.h), (0, 0, 0, 0))
        hdr = ImageDraw.Draw(halo)
        hdr.text((x, y + max(1, int(round(2.0 * self.s)))), s, font=font, anchor=anchor,
                 fill=(*COL_SHADOW, int(225 * alpha)),
                 stroke_width=sw, stroke_fill=(*COL_SHADOW, int(185 * alpha)))
        box = halo.getbbox()
        if box:
            pad = max(5, int(round(12 * self.s)))
            b = (max(0, box[0]-pad), max(0, box[1]-pad), min(self.w, box[2]+pad), min(self.h, box[3]+pad))
            sub = halo.crop(b).filter(ImageFilter.GaussianBlur(radius=max(1.5, 4.2 * self.s)))
            self.img.alpha_composite(sub, dest=(b[0], b[1]))
        self.dr.text((x, y), s, font=font, anchor=anchor, fill=(*color, a255))

    def label(self, s, x, y, size_1080=64, weight="medium", color=COL_WHITE, alpha=1.0, anchor="mm"):
        if alpha <= 0.01 or not s:
            return
        eff_sz = max(44.0, float(size_1080))
        font = get_font(weight, eff_sz * self.s)
        self._draw_text_shadow(s, x, y, font, anchor, alpha, color)

    def line(self, p0, p1, color=COL_AMBER, alpha=1.0, width_1080=2.4):
        if alpha <= 0.01:
            return
        w_px = max(1, int(round(width_1080 * self.s)))
        a = int(round(255 * max(0.0, min(1.0, alpha))))
        self.dr.line([p0, p1], fill=(*COL_SHADOW, int(a * 0.70)), width=w_px + max(2, int(round(2 * self.s))))
        self.dr.line([p0, p1], fill=(*color, a), width=w_px)

    def dot(self, p, r_1080=6.0, color=COL_AMBER, alpha=1.0):
        if alpha <= 0.01:
            return
        r = max(2.2, r_1080 * self.s)
        a = int(round(255 * max(0.0, min(1.0, alpha))))
        self.dr.ellipse([p[0]-r-1, p[1]-r-1, p[0]+r+1, p[1]+r+1], fill=(*COL_SHADOW, int(a * 0.75)))
        self.dr.ellipse([p[0]-r, p[1]-r, p[0]+r, p[1]+r], fill=(*color, a))

    def measure_span(self, p0, p1, text, subtext="", alpha=1.0, color=COL_AMBER, offset_y_1080=-54, progress=1.0):
        if alpha <= 0.01:
            return
        x0, y0 = p0; x1, y1 = p1
        dx, dy = x1 - x0, y1 - y0
        L = math.hypot(dx, dy)
        if L < 8.0:
            return
        ux, uy = dx / L, dy / L
        nx, ny = -uy, ux
        mx, my = 0.5 * (x0 + x1), 0.5 * (y0 + y1)
        half = 0.5 * L * max(0.0, min(1.0, progress))
        q0 = (mx - ux * half, my - uy * half)
        q1 = (mx + ux * half, my + uy * half)
        tick = 12.0 * self.s
        self.line(q0, q1, color=color, alpha=alpha * 0.85, width_1080=2.4)
        self.line((q0[0]-nx*tick, q0[1]-ny*tick), (q0[0]+nx*tick, q0[1]+ny*tick), color=color, alpha=alpha, width_1080=2.6)
        self.line((q1[0]-nx*tick, q1[1]-ny*tick), (q1[0]+nx*tick, q1[1]+ny*tick), color=color, alpha=alpha, width_1080=2.6)
        self.dot(q0, r_1080=5.0, color=color, alpha=alpha)
        self.dot(q1, r_1080=5.0, color=color, alpha=alpha)
        tx = mx + nx * (offset_y_1080 * self.s)
        ty = my + ny * (offset_y_1080 * self.s)
        self.label(text, tx, ty, size_1080=66, weight="medium", color=COL_WHITE, alpha=alpha)
        if subtext:
            self.label(subtext, tx, ty + 62 * self.s, size_1080=46, weight="regular", color=COL_MUTED, alpha=alpha * 0.92)

    def vertical_measure(self, x, y_top, y_bot, text, subtext="", alpha=1.0, color=COL_AMBER, side=1):
        if alpha <= 0.01:
            return
        tick = 18.0 * self.s
        self.line((x, y_top), (x, y_bot), color=color, alpha=alpha * 0.90, width_1080=2.8)
        self.line((x - tick, y_top), (x + tick, y_top), color=color, alpha=alpha, width_1080=3.0)
        self.line((x - tick, y_bot), (x + tick, y_bot), color=color, alpha=alpha, width_1080=3.0)
        ym = 0.5 * (y_top + y_bot)
        tx = x + side * 38.0 * self.s
        anc = "lm" if side > 0 else "rm"
        self.label(text, tx, ym - (26 * self.s if subtext else 0), size_1080=68, weight="medium", color=COL_WHITE, alpha=alpha, anchor=anc)
        if subtext:
            self.label(subtext, tx, ym + 42 * self.s, size_1080=46, weight="regular", color=COL_MUTED, alpha=alpha * 0.92, anchor=anc)

    def composite(self, rgb_arr):
        ov = np.array(self.img, dtype=np.uint8)
        a = ov[:, :, 3:4].astype(np.float32) * (1.0 / 255.0)
        out = rgb_arr.astype(np.float32) * (1.0 - a) + ov[:, :, :3].astype(np.float32) * a
        return np.clip(out + 0.5, 0, 255).astype(np.uint8)
