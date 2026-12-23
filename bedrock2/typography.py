import os
import math
import numpy as np
import cv2 as c
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from functools import lru_cache

COL_PRIMARY   = (246, 244, 236)
COL_WATER     = (124, 214, 226)
COL_MEASURE   = (245, 194, 92)
COL_SECONDARY = (196, 206, 210)
COL_SHADOW    = (10, 18, 24)
COL_PILL_BG   = (14, 24, 32)

FONT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fonts')
FONT_MAP = {
    'heavy':    'Lato-Heavy.ttf',
    'bold':     'Lato-Bold.ttf',
    'semibold': 'Lato-Semibold.ttf',
    'medium':   'Lato-Medium.ttf',
    'regular':  'Lato-Regular.ttf',
}

@lru_cache(maxsize=128)
def get_font(weight, px):
    px = max(10, int(round(px)))
    path = os.path.join(FONT_DIR, FONT_MAP.get(weight, 'Lato-Bold.ttf'))
    if not os.path.exists(path):
        path = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
    return ImageFont.truetype(path, px)

def smoothstep(t, a, b):
    if b <= a:
        return 1.0 if t >= b else 0.0
    u = max(0.0, min(1.0, (t - a) / (b - a)))
    return u * u * (3.0 - 2.0 * u)

def fade_envelope(t, t_in, t_out, fade_in=0.25, fade_out=0.25):
    if t < t_in or t > t_out:
        return 0.0
    a = smoothstep(t, t_in, t_in + fade_in) if fade_in > 0 else 1.0
    b = 1.0 - smoothstep(t, t_out - fade_out, t_out) if fade_out > 0 else 1.0
    return max(0.0, min(1.0, a * b))

class OverlayCanvas:
    def __init__(self, w, h):
        self.w = w
        self.h = h
        self.s = w / 1920.0
        self.img = Image.new('RGBA', (w, h), (0, 0, 0, 0))
        self.dr = ImageDraw.Draw(self.img)

    def text(self, s, x, y, size_1080=46, weight='bold', color=COL_PRIMARY,
             alpha=1.0, anchor='mm', shadow=True, pill=False, pill_alpha=0.58):
        if alpha <= 0.01 or not s:
            return
        size_1080 = max(36, size_1080 * (1.3 if size_1080 < 58 else 1.2))
        font = get_font(weight, size_1080 * self.s)
        a255 = int(round(255 * max(0.0, min(1.0, alpha))))
        bbox = self.dr.textbbox((x, y), s, font=font, anchor=anchor)
        sw = max(2, int(round(size_1080 * 0.07 * self.s)))
        halo = Image.new('RGBA', (self.w, self.h), (0, 0, 0, 0))
        ImageDraw.Draw(halo).text((x, y), s, font=font, anchor=anchor, fill=(*COL_SHADOW, int(200 * alpha)),
                                  stroke_width=sw, stroke_fill=(*COL_SHADOW, int(150 * alpha)))
        box = halo.getbbox()
        if box:
            pad = sw * 4
            box = (max(0, box[0] - pad), max(0, box[1] - pad), min(self.w, box[2] + pad), min(self.h, box[3] + pad))
            self.img.alpha_composite(halo.crop(box).filter(ImageFilter.GaussianBlur(sw)), box[:2])
        self.dr.text((x, y), s, font=font, anchor=anchor, fill=(*color, a255),
                     stroke_width=max(1, sw // 3), stroke_fill=(*COL_SHADOW, a255))

    def measurement_line(self, p1, p2, progress=1.0, alpha=1.0, color=COL_MEASURE,
                         width_1080=3.5, ticks=True, dots=True):
        if alpha <= 0.01 or progress <= 0.01:
            return
        progress = max(0.0, min(1.0, progress))
        x1, y1 = float(p1[0]), float(p1[1])
        x2, y2 = float(p2[0]), float(p2[1])
        xe = x1 + (x2 - x1) * progress
        ye = y1 + (y2 - y1) * progress
        lw = max(1, int(round(width_1080 * self.s)))
        a255 = int(round(255 * alpha))
        sa = int(round(160 * alpha))
        off = max(1, int(round(2.0 * self.s)))

        self.dr.line([(x1 + off, y1 + off), (xe + off, ye + off)], fill=(*COL_SHADOW, sa), width=lw + 2)
        self.dr.line([(x1, y1), (xe, ye)], fill=(*color, a255), width=lw)

        dx, dy = x2 - x1, y2 - y1
        dist = math.hypot(dx, dy) + 1e-6
        nx, ny = -dy / dist, dx / dist
        tk = 12.0 * self.s

        if ticks:
            self.dr.line([(x1 - nx * tk, y1 - ny * tk), (x1 + nx * tk, y1 + ny * tk)],
                         fill=(*color, a255), width=lw)
            if progress > 0.96:
                self.dr.line([(xe - nx * tk, ye - ny * tk), (xe + nx * tk, ye + ny * tk)],
                             fill=(*color, a255), width=lw)
        if dots:
            r = max(3, int(round(6.5 * self.s)))
            for px, py in ([(x1, y1)] + ([(xe, ye)] if progress > 0.96 else [])):
                self.dr.ellipse([px - r - 2, py - r - 2, px + r + 2, py + r + 2], fill=(*COL_SHADOW, sa))
                self.dr.ellipse([px - r, py - r, px + r, py + r], fill=(*color, a255))

    def callout_pin(self, px, py, text, lx=None, ly=None, alpha=1.0,
                    color=COL_PRIMARY, accent=COL_MEASURE, size_1080=42):
        if alpha <= 0.01:
            return
        a255 = int(round(255 * alpha))
        r = max(3, int(round(7 * self.s)))
        r_ring = max(6, int(round(13 * self.s)))
        self.dr.ellipse([px - r_ring, py - r_ring, px + r_ring, py + r_ring],
                        outline=(*accent, int(round(190 * alpha))), width=max(1, int(round(2.5 * self.s))))
        self.dr.ellipse([px - r, py - r, px + r, py + r], fill=(*accent, a255))
        if lx is None:
            lx = px
        if ly is None:
            ly = py - 52 * self.s
        if math.hypot(lx - px, ly - py) > 20 * self.s:
            self.dr.line([(px, py - r_ring), (lx, ly + 18 * self.s)],
                         fill=(*accent, int(round(200 * alpha))), width=max(1, int(round(2 * self.s))))
        self.text(text, lx, ly, size_1080=size_1080, weight='bold', color=color,
                  alpha=alpha, anchor='mm', shadow=True, pill=True, pill_alpha=0.55)

    def depth_badge(self, drop_ft, alpha=1.0):
        if alpha <= 0.01:
            return
        x, y = self.w * 0.05, self.h * 0.80
        0 and self.text('WATER LEVEL DOWN', x, y - 112 * self.s, size_1080=34, color=COL_PRIMARY, alpha=alpha, anchor='lm')
        self.text(f'−{int(round(drop_ft))} FT', x, y, size_1080=130, weight='heavy', color=COL_MEASURE, alpha=alpha, anchor='lm')

    def composite(self, im_rgb):
        base = Image.fromarray(im_rgb).convert('RGBA')
        out = Image.alpha_composite(base, self.img)
        return np.asarray(out.convert('RGB'))

def draw_progressive_route(im, pts, progress, color=COL_MEASURE, width_1080=7, alpha=1.0):
    if alpha <= 0.01 or progress <= 0.01 or len(pts) < 2:
        return
    h, w = im.shape[:2]
    s = w / 1920.0
    pts_arr = np.array(pts, dtype=np.float32)
    segs = np.linalg.norm(np.diff(pts_arr, axis=0), axis=1)
    cum = np.concatenate([[0.0], np.cumsum(segs)])
    total = cum[-1]
    if total < 1e-3:
        return
    target = total * max(0.0, min(1.0, progress))
    drawn = [pts_arr[0]]
    for i in range(len(segs)):
        if cum[i + 1] <= target:
            drawn.append(pts_arr[i + 1])
        else:
            frac = (target - cum[i]) / max(1e-6, segs[i])
            drawn.append(pts_arr[i] + frac * (pts_arr[i + 1] - pts_arr[i]))
            break
    poly = np.int32(np.round(drawn))
    if len(poly) < 2:
        return
    ov = im.copy()
    lw = max(2, int(round(width_1080 * s)))
    c.polylines(ov, [poly], False, COL_SHADOW, lw + max(4, int(round(6 * s))), c.LINE_AA)
    c.polylines(ov, [poly], False, color, lw, c.LINE_AA)
    c.addWeighted(ov, alpha, im, 1.0 - alpha, 0, dst=im)

def draw_region_tint(im, mask, tint_rgb=(175, 65, 75), border_rgb=(246, 244, 236),
                     fill_alpha=0.28, border_alpha=0.85, border_w_1080=3.5):
    if (fill_alpha <= 0.01 and border_alpha <= 0.01) or mask is None:
        return
    h, w = im.shape[:2]
    s = w / 1920.0
    if fill_alpha > 0.01:
        tint = np.empty_like(im)
        tint[:] = tint_rgb
        m = (mask > 0)
        if np.any(m):
            im[m] = np.clip(im[m].astype(np.float32) * (1.0 - fill_alpha) +
                            tint[m].astype(np.float32) * fill_alpha, 0, 255).astype(np.uint8)
    if border_alpha > 0.01:
        cs, _ = c.findContours(mask, c.RETR_EXTERNAL, c.CHAIN_APPROX_SIMPLE)
        if cs:
            ov = im.copy()
            lw = max(1, int(round(border_w_1080 * s)))
            c.drawContours(ov, cs, -1, border_rgb, lw, c.LINE_AA)
            c.addWeighted(ov, border_alpha, im, 1.0 - border_alpha, 0, dst=im)
