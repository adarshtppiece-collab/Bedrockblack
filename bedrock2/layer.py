from functools import lru_cache
import random
import numpy as np
import cv2 as c
import ctypes as ct
from math import *
from typography import (
    OverlayCanvas, COL_PRIMARY, COL_WATER, COL_MEASURE, COL_SECONDARY,
    smoothstep as ss, fade_envelope as fade, draw_progressive_route
)

@lru_cache(None)
def load(name):
    return {k: np.ascontiguousarray(v) for k, v in np.load(name + '.npz').items()}

def compose(im, t, w, h, lib, pt, x, y, L, A, p, drop, start, D, counter_active=False):
    z = np.full((h, w), -1e6, 'f')
    s = w / 1920.0

    def ptr(a):
        return ct.c_void_p(a.ctypes.data)

    def model(name, X, Y, S, angle=0, tint=(1, 1, 1), step=0, stretch=1):
        d = load(name)
        f = d['f']
        tex = d['tex']
        v = d['v'][step]
        a, b, H = v.T
        ca, sa = cos(angle), sin(angle)
        a, b = S * (a * ca - b * sa) + X - x, S * (a * sa + b * ca) + Y - y
        U = a * cos(A) + b * sin(A)
        V = b * cos(A) - a * sin(A)
        H = H * S * stretch
        q = np.maximum(.22, L * (1 + p * .45) - V * p)
        P = np.ascontiguousarray(
            np.column_stack([
                w * (.5 + U * (1 + p * .45) / q),
                h * .5 + w * (V - H * (.24 + p * .68)) / q,
                w * (V * .87 + H) / L
            ]),
            'f'
        )
        lib.mesh(ptr(im), ptr(z), w, h, ptr(P), ptr(f), len(f),
                 ptr(d['uv']), ptr(tex), len(tex), *map(ct.c_float, tint))

    def raw_line(a, b, col=(255, 213, 119), width=2):
        c.line(im, tuple(map(int, a)), tuple(map(int, b)), col, max(1, round(width * w / 1280)), c.LINE_AA)

    ov = OverlayCanvas(w, h)

    # =========================================================================
    # 1. CHICAGO WATERFRONT RETURN (472.94 - 479.30)
    # =========================================================================
    if 472.94 <= t < 479.30:
        if L > 15:
            for j in range(-33, 33):
                raw_line(pt(-40, j), pt(-1, j), (82, 88, 82), 2.5)
                if j < 0:
                    raw_line(pt(j, -40), pt(j, 13), (82, 88, 82), 2.5)
            model('city', -12, 0, .00374, 0, (.68, .73, .77), stretch=2.4)

        def ring(rad, Z, n=56):
            return [pt(16 + rad * cos(i * tau / n), rad * sin(i * tau / n), Z) for i in range(n)]
        for rad, top, low, hi, col in [
            (1.12, 1.12, 0, .27, (95, 103, 102)),
            (1, 1, .27, 1.04, (176, 90, 55)),
            (1.1, .55, 1.04, 1.28, (61, 75, 78)),
            (.34, .34, 1.28, 1.95, (225, 212, 173)),
            (.44, 0, 1.95, 2.23, (81, 61, 44)),
        ]:
            a_r, b_r = ring(rad, low), ring(top, hi)
            for i in sorted(range(56), key=lambda j: a_r[j][1]):
                C = tuple(int(v * (.77 + .23 * cos(i * tau / 56 + 2))) for v in col)
                c.fillConvexPoly(im, np.int32([a_r[i - 1], a_r[i], b_r[i], b_r[i - 1]]), C, c.LINE_AA)
                if hi == 1.04 and i % 4 == 0 and a_r[i][1] > pt(16, 0)[1]:
                    X, Y = a_r[i]
                    raw_line((X, Y - w / L * .16), (X, Y - w / L * .49), (28, 43, 48), max(1, 130 / L))
            c.fillPoly(im, [np.int32(b_r)], col, c.LINE_AA)

        px, py = pt(-10, 0, 1.0)
        ov.callout_pin(px, py, 'CHICAGO', lx=px, ly=py - 72 * s,
                       alpha=fade(t, 474.80, 479.10, 0.30, 0.30), size_1080=46)

    # =========================================================================
    # 2. RIDGE AVENUE & EVANSTON STREET GRID (479.30 - 496.02 & 515.98 - 536.82)
    # =========================================================================
    if (479.30 <= t < 496.02) or (515.98 <= t <= 536.90):
        def road(b_val):
            return -6.0 + 1.15 * sin(0.22 * b_val) + 0.055 * (b_val + 25.0)

        # Clean suburban street grid
        for a_g in range(-28, 1, 4):
            raw_line(pt(a_g, y - 30), pt(a_g, y + 14), (78, 82, 74), 2.5)
        for b_g in range(-76, 18, 4):
            raw_line(pt(-32, b_g), pt(-0.8, b_g), (86, 88, 82), 2.5)

        # Subtle raised sand-gravel embankment beneath Ridge Avenue
        road_pts = [pt(road(y - 26 + j * 0.25), y - 26 + j * 0.25) for j in range(160)]
        draw_progressive_route(im, road_pts, 1.0, color=(196, 166, 108), width_1080=20, alpha=0.55)
        draw_progressive_route(im, road_pts, 1.0, color=(74, 72, 68), width_1080=10, alpha=0.92)

        # Neighborhood houses & trees (deterministic RNG so zero flicker across frames)
        R = random.Random(53)
        for b_h in range(-72, 16):
            for a_h in range(-26, 0):
                v = int(45 * R.random())
                if a_h % 4 == 0 or b_h % 4 == 0 or abs(a_h - road(b_h)) < 0.95:
                    continue
                X, Y = pt(a_h, b_h)
                S_h = w / L * 0.24
                if not (-40 < X < w + 40 and -40 < Y < h + 40):
                    continue
                c.ellipse(im, (int(X + S_h), int(Y)), (max(1, int(S_h * 0.85)), max(1, int(S_h * 0.72))),
                          0, 0, 360, (44, 68 + v, 44), -1, c.LINE_AA)
                c.fillPoly(im, [np.int32([(X - S_h, Y), (X + S_h, Y), (X + S_h, Y - S_h), (X - S_h, Y - S_h)])],
                           (202, 180, 140), c.LINE_AA)
                c.fillPoly(im, [np.int32([(X - S_h, Y - S_h), (X, Y - 1.65 * S_h), (X + S_h, Y - S_h)])],
                           (114 + v // 2, 74, 60), c.LINE_AA)

        # Subtle car cruising along Ridge Avenue ("unnoticed from a car" 516.5 - 522.0)
        if 516.2 <= t < 523.0:
            b_car = y + 6.0 - (t - 516.2) * 2.1
            cx_c, cy_c = pt(road(b_car), b_car)
            c.ellipse(im, (cx_c, cy_c), (max(2, int(4.5 * s)), max(3, int(8.5 * s))), 0, 0, 360, (242, 240, 232), -1, c.LINE_AA)

        # Luminous amber ancient shoreline trace along Ridge Avenue!
        if 487.50 <= t < 495.90:
            draw_progressive_route(im, road_pts[::-1], ss(t, 487.85, 492.50), color=COL_MEASURE, width_1080=9, alpha=0.92)
            rx, ry = pt(road(y - 2.0), y - 2.0)
            ov.callout_pin(rx, ry, 'RIDGE AVENUE', lx=rx + 180 * s, ly=ry - 50 * s,
                           alpha=fade(t, 487.85, 495.70, 0.25, 0.30), size_1080=46)
        if t >= 522.20:
            draw_progressive_route(im, road_pts[::-1], ss(t, 522.20, 526.80), color=COL_MEASURE, width_1080=20, alpha=0.32)
            draw_progressive_route(im, road_pts[::-1], ss(t, 522.20, 526.80), color=COL_MEASURE, width_1080=7, alpha=0.95)
            rx, ry = pt(road(y - 1.5), y - 1.5)
            ov.text('ANCIENT SHORELINE · RIDGE AVENUE', w * 0.5, h * 0.13, 48, 'heavy', COL_MEASURE,
                    fade(t, 523.00, 535.80, 0.35, 0.60))

    # =========================================================================
    # 3. CARTOGRAPHIC PROGRESSIVE ROUTES, PINS & WORD-SYNCED LABELS
    # =========================================================================
    # 12.78 - 19.58: Water escaping eastward from Huron through North Bay to Ottawa River
    if 12.78 <= t < 19.58:
        nb_route = [
            pt(-81.75, -45.88 * 1.4),
            pt(-80.60, -46.08 * 1.4),
            pt(-79.46, -46.31 * 1.4),
            pt(-78.72, -46.32 * 1.4),
            pt(-77.70, -46.02 * 1.4),
            pt(-76.50, -45.55 * 1.4),
        ]
        prog_r = ss(t, 14.70, 18.80)
        draw_progressive_route(im, nb_route, prog_r, color=COL_WATER, width_1080=22, alpha=0.35)
        draw_progressive_route(im, nb_route, prog_r, color=COL_MEASURE, width_1080=7, alpha=0.95)
        nx, ny = pt(-79.46, -46.31 * 1.4)
        ov.callout_pin(nx, ny, 'NORTH BAY', lx=nx, ly=ny - 68 * s,
                       alpha=fade(t, 12.85, 19.45, 0.25, 0.25), size_1080=42)
        if t >= 17.80:
            ox, oy = pt(-77.45, -45.92 * 1.4)
            ov.callout_pin(ox, oy, 'OTTAWA RIVER', lx=ox - 20 * s, ly=oy + 76 * s,
                           alpha=fade(t, 18.00, 19.48, 0.22, 0.20), size_1080=40, accent=COL_WATER)

    # 28.70 - 35.42: Lake Chippewa & Lake Stanley
    if 28.70 <= t < 32.45:
        cx, cy = pt(-86.85, -44.15 * 1.4)
        ov.text('LAKE CHIPPEWA', cx, cy, 52, 'heavy', COL_WATER, fade(t, 28.81, 32.35, 0.25, 0.25))
    if 32.45 <= t < 35.42:
        sx, sy = pt(-82.55, -44.85 * 1.4)
        ov.text('LAKE STANLEY', sx, sy, 52, 'heavy', COL_WATER, fade(t, 32.77, 35.35, 0.25, 0.20))

    # 35.42 - 42.50: Hunting grounds / Alpena-Amberley Ridge
    if 35.42 <= t < 42.50:
        rx, ry = pt(-82.55, -44.58 * 1.4)
        ov.text('ALPENA–AMBERLEY RIDGE', rx, ry - 72 * s, 46, 'heavy', COL_PRIMARY,
                fade(t, 37.05, 42.35, 0.30, 0.30))

    # 71.38 - 83.62: Ongoing Isostatic Rebound across northern Great Lakes ("still happening")
    if 71.38 <= t < 83.62:
        a_rb = fade(t, 73.80, 83.40, 0.45, 0.35)
        if a_rb > 0.01:
            ov_a = im.copy()
            pulse = 0.5 + 0.5 * sin((t - 73.8) * 2.2)
            for lon_a, lat_a in [(-87.5, 48.3), (-84.2, 47.4), (-81.2, 46.8), (-79.4, 46.3)]:
                ax, ay = pt(lon_a, -lat_a * 1.4)
                c.arrowedLine(ov_a, (ax, int(ay + 24 * s)), (ax, int(ay - (36 + 18 * pulse) * s)),
                              COL_MEASURE, max(3, int(6 * s)), c.LINE_AA, tipLength=0.35)
            c.addWeighted(ov_a, 0.85 * a_rb, im, 1.0 - 0.85 * a_rb, 0, dst=im)
            ov.text('STILL RISING TODAY', w * 0.5, h * 0.13, 52, 'heavy', COL_MEASURE,
                    fade(t, 74.61, 82.80, 0.35, 0.35))

    # 90.58 - 102.54: Lake Erie empty at -210 ft
    if 90.58 <= t < 94.86:
        ex, ey = pt(-81.2, -42.2 * 1.4)
        ov.text('LAKE ERIE', ex, ey - 55 * s, 50, 'heavy', COL_PRIMARY, fade(t, 92.50, 94.80, 0.25, 0.20))

    # 102.54 - 107.86: Niagara River carrying water north to Lake Ontario (clean seam-free map!)
    if 102.54 <= t < 107.86:
        niag_pts = [
            pt(-78.91, -42.88 * 1.4),
            pt(-78.96, -42.96 * 1.4),
            pt(-79.05, -43.06 * 1.4),
            pt(-79.07, -43.16 * 1.4),
            pt(-79.07, -43.26 * 1.4),
        ]
        draw_progressive_route(im, niag_pts, ss(t, 103.50, 107.20), color=COL_WATER, width_1080=16, alpha=0.45)
        draw_progressive_route(im, niag_pts, ss(t, 103.50, 107.20), color=COL_MEASURE, width_1080=6, alpha=0.95)
        nx, ny = pt(-79.06, -43.08 * 1.4)
        ov.callout_pin(nx, ny, 'NIAGARA RIVER', lx=nx + 185 * s, ly=ny - 18 * s,
                       alpha=fade(t, 104.25, 107.75, 0.22, 0.20), size_1080=42)
        if t >= 106.50:
            ox, oy = pt(-79.05, -43.38 * 1.4)
            ov.text('LAKE ONTARIO', ox, oy, 46, 'heavy', COL_WATER, fade(t, 106.70, 107.82, 0.20, 0.15))

    # 145.98 - 170.86: Lake Ontario -> Rochester Basin
    if 146.20 <= t < 153.50:
        ox, oy = pt(-77.85, -43.65 * 1.4)
        ov.text('LAKE ONTARIO', ox, oy - 70 * s, 50, 'heavy', COL_PRIMARY, fade(t, 146.40, 153.30, 0.30, 0.30))
    if 163.22 <= t < 170.86:
        rx, ry = pt(-77.05, -43.52 * 1.4)
        ov.callout_pin(rx, ry, 'ROCHESTER BASIN', lx=rx, ly=ry - 78 * s,
                       alpha=fade(t, 164.80, 170.75, 0.25, 0.20), size_1080=46)
        if t >= 167.90:
            ov.text('560 FT BELOW SEA LEVEL', w * 0.5, h * 0.84, 52, 'heavy', COL_MEASURE,
                    fade(t, 168.06, 170.75, 0.22, 0.20))

    # 185.38 - 194.32: Lake Michigan below sea level
    if 187.80 <= t < 194.25:
        mx, my = pt(-86.8, -44.2 * 1.4)
        ov.text('LAKE MICHIGAN', mx, my - 56 * s, 50, 'heavy', COL_PRIMARY, fade(t, 188.60, 194.15, 0.25, 0.25))
        if t >= 191.20:
            ov.text('BELOW SEA LEVEL', w * 0.5, h * 0.84, 48, 'heavy', COL_MEASURE, fade(t, 191.50, 194.15, 0.25, 0.25))

    # 194.32 - 239.90: Milwaukee -> Mid-Lake Plateau -> Chippewa Basin
    if 194.32 <= t < 204.38:
        mx, my = pt(-87.90, -43.04 * 1.4)
        ov.callout_pin(mx, my, 'MILWAUKEE', lx=mx - 120 * s, ly=my - 54 * s,
                       alpha=fade(t, 197.60, 204.20, 0.25, 0.25), size_1080=42)
    if 209.42 <= t < 224.20:
        px, py = pt(-87.02, -43.28 * 1.4)
        ov.text('MID-LAKE PLATEAU', px, py - 88 * s, 50, 'heavy', COL_MEASURE,
                fade(t, 210.40, 219.50, 0.25, 0.35))
    if 234.26 <= t < 239.90:
        cx, cy = pt(-86.65, -44.65 * 1.4)
        ov.text('CHIPPEWA BASIN', cx, cy, 50, 'heavy', COL_WATER, fade(t, 236.30, 239.80, 0.25, 0.20))

    # 292.98 - 318.86: Four Lakes Disappearing Countdown -> Superior Remains
    if 292.98 <= t < 298.78:
        ov.text('LAKE HURON · EMPTY', w * 0.5, h * 0.13, 54, 'heavy', COL_PRIMARY, fade(t, 296.40, 298.70, 0.22, 0.20))
    if 298.78 <= t < 302.62:
        ov.text('LAKE ONTARIO · EMPTY', w * 0.5, h * 0.13, 54, 'heavy', COL_PRIMARY, fade(t, 300.50, 302.55, 0.20, 0.18))
    if 302.62 <= t < 309.18:
        ov.text('LAKE MICHIGAN · EMPTY', w * 0.5, h * 0.13, 54, 'heavy', COL_PRIMARY, fade(t, 304.20, 307.90, 0.20, 0.20))
    if 308.22 <= t < 318.86:
        ov.text('LAKE SUPERIOR', w * 0.5, h * 0.12, 56, 'heavy', COL_PRIMARY, fade(t, 308.22, 318.70, 0.25, 0.25))
        if t >= 315.80:
            ov.text('> 400 FT REMAINING', w * 0.68, h * 0.84, 52, 'heavy', COL_MEASURE,
                    fade(t, 316.20, 318.70, 0.20, 0.20))

    # 318.86 - 345.94 & 381.66 - 395.86 & 455.86 - 459.62: Isle Royale labels
    if 324.80 <= t < 331.40:
        ov.text('ISLE ROYALE', w * 0.5, h * 0.13, 58, 'heavy', COL_PRIMARY, fade(t, 325.20, 331.20, 0.25, 0.30))
    if 381.66 <= t < 388.00:
        ov.text('ISLE ROYALE', w * 0.5, h * 0.13, 56, 'heavy', COL_PRIMARY, fade(t, 381.80, 387.80, 0.25, 0.30))
    if 456.80 <= t < 459.55:
        ov.text('ISLE ROYALE', w * 0.5, h * 0.13, 52, 'heavy', COL_PRIMARY, fade(t, 457.20, 459.50, 0.20, 0.18))

    # 418.84 - 433.54: Deepest Superior last puddle
    if 418.84 <= t < 433.54:
        px, py = pt(-86.60, -46.925 * 1.4)
        a_lp = fade(t, 420.5, 433.2, 0.30, 0.30)
        if a_lp > 0.01:
            r_ring = max(14, int(34 * s))
            ov.dr.ellipse([px - r_ring, py - r_ring, px + r_ring, py + r_ring],
                          outline=(*COL_MEASURE, int(220 * a_lp)), width=max(2, int(3.5 * s)))
            ov.text('DEEPEST BASIN · 1,332 FT', px, py - 64 * s, 42, 'heavy', COL_MEASURE, a_lp)

    # Large V4 bottom-left amber depth counter (EXACT Part 1 V4 typography.depth_badge!)
    if counter_active and drop >= 0.5:
        ov.depth_badge(drop, alpha=1.0)

    return ov.composite(im)
