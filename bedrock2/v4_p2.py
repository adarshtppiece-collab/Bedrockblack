"""BEDROCK EP001 PART 2 V4 — Visual Identity, Cartography & Scientific Cutaways.
Matches Part 1 V4 visual DNA exactly and begins bit-for-bit identically to Part 1 V4's final frame.
"""
import heapq
import math
from functools import lru_cache
from math import cos, sin
import numpy as np
import cv2 as c
from typography import (
    OverlayCanvas, COL_PRIMARY, COL_WATER, COL_MEASURE, COL_SECONDARY,
    COL_SHADOW, smoothstep as ss, fade_envelope as fade, draw_progressive_route
)

def px(lon): return (lon + 94.0) * 320.0
def py(lat): return (50.0 - lat) * 448.0

LAKES = {
    'Superior': (-87.5, 47.6, -92.3, -84.45, 46.4, 49.1),
    'Michigan': (-87.0, 43.5, -88.2, -84.75, 41.5, 46.2),
    'Huron':    (-82.4, 44.8, -84.75, -79.6, 43.0, 46.4),
    'Erie':     (-81.2, 42.2, -83.6, -78.8,  41.3, 42.93),
    'Ontario':  (-77.9, 43.65, -79.95, -76.0, 43.15, 44.3),
}

@lru_cache(None)
def lake_labels(key):
    D = lake_labels.D
    out = np.zeros(D.shape, np.uint8)
    for i, (name, (lon, lat, a, b, lo, hi)) in enumerate(LAKES.items(), 1):
        x0, x1 = max(0, int(px(a))), min(D.shape[1], int(px(b)))
        y0, y1 = max(0, int(py(hi))), min(D.shape[0], int(py(lo)))
        m = (D[y0:y1, x0:x1] > 0).astype(np.uint8)
        _, lab, stats, _ = c.connectedComponentsWithStats(m, 8)
        big = 1 + int(np.argmax(stats[1:, c.CC_STAT_AREA]))
        out[y0:y1, x0:x1][lab == big] = i
    return out

def screen_to_data(w, h, x, y, L, p, A):
    v = ((np.arange(h) + 0.5 - h * 0.5) / w)[:, None]
    u = ((np.arange(w) + 0.5) / w - 0.5)[None, :]
    q = 1.0 + v * p
    X = u * L / q
    Y = np.broadcast_to(v * L * (1.0 + p * 0.45) / q, X.shape)
    wx, wy = x + X * cos(A) - Y * sin(A), y + X * sin(A) + Y * cos(A)
    return ((wx + 94.0) * 320.0).astype(np.float32), ((50.0 + wy / 1.4) * 448.0).astype(np.float32)

def tint(im, mask, rgb, fill, edge):
    if fill <= 0.01 and edge <= 0.01:
        return
    m = mask > 0
    if fill > 0.01 and np.any(m):
        im[m] = (im[m] * (1.0 - fill) + np.array(rgb) * fill).astype(np.uint8)
    if edge > 0.01:
        cs, _ = c.findContours(mask, c.RETR_LIST, c.CHAIN_APPROX_SIMPLE)
        o = im.copy()
        c.drawContours(o, cs, -1, rgb, max(2, round(im.shape[1] / 640)), c.LINE_AA)
        c.addWeighted(o, edge, im, 1.0 - edge, 0, dst=im)

# Word-synced lake outline highlights for Part 2
LAKE_CUES = [
    ('Michigan', 13.47, 19.40),
    ('Huron',    14.09, 19.40),
    ('Michigan', 28.81, 32.30),
    ('Huron',    32.77, 35.40),
    ('Erie',     90.73, 94.86),
    ('Ontario', 106.94, 107.86),
    ('Ontario', 146.20, 154.00),
    ('Michigan',188.50, 194.25),
    ('Huron',   293.00, 298.60),
    ('Ontario', 298.80, 302.50),
    ('Michigan',302.70, 308.00),
    ('Superior',308.22, 318.70),
    ('Superior',396.00, 402.50),
    ('Erie',    465.79, 472.80),
]

def highlights(im, t, w, x, y, L, p, A, D):
    active = [(n, a, b) for n, a, b in LAKE_CUES if a <= t < b]
    if not active:
        return
    lake_labels.D = D
    mx, my = screen_to_data(w, im.shape[0], x, y, L, p, A)
    lab = c.remap(lake_labels(0), mx, my, c.INTER_NEAREST)
    for name, a, b in active:
        k = fade(t, a, b, 0.45, 0.35)
        m = (lab == list(LAKES).index(name) + 1).astype(np.uint8)
        tint(im, m, COL_MEASURE, 0.08 * k, 0.85 * k)

@lru_cache(None)
def ridge_path():
    """Bathymetry-computed shallow corridor across Lake Huron (exact Part 1 V4 algorithm)."""
    D = ridge_path.D
    f = 12
    x0, x1, y0, y1 = int(px(-83.7)), int(px(-81.3)), int(py(45.5)), int(py(43.7))
    Z = D[y0:y1:f, x0:x1:f].astype(np.float32) * 0.01
    H, W = Z.shape
    def node(lon, lat): return (int((py(lat) - y0) / f), int((px(lon) - x0) / f))
    start, goal = node(-83.40, 45.02), node(-81.70, 44.12)
    best, prev, q = {start: 0.0}, {}, [(0.0, start)]
    while q:
        d, n = heapq.heappop(q)
        if n == goal:
            break
        if d > best[n]:
            continue
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1):
                m = (n[0] + di, n[1] + dj)
                if m == n or not (0 <= m[0] < H and 0 <= m[1] < W):
                    continue
                nd = d + (di * di + dj * dj) ** 0.5 * (1.0 + (max(0.0, Z[m] - 20.0) / 12.0) ** 3)
                if nd < best.get(m, 1e18):
                    best[m], prev[m] = nd, n
                    heapq.heappush(q, (nd, m))
    path = [goal]
    while path[-1] != start:
        path.append(prev[path[-1]])
    pts = np.array([((j * f + x0) / 320.0 - 94.0, 50.0 - (i * f + y0) / 448.0) for i, j in path[::-1]])
    k = np.ones(5) / 5.0
    return np.column_stack([np.convolve(np.pad(pts[:, a], 2, 'edge'), k, 'valid') for a in (0, 1)])

def ridge(im, t, pt, D):
    if 36.20 <= t < 42.45:
        prog, a = ss(t, 36.40, 39.20), fade(t, 36.20, 42.45, 0.30, 0.35)
    elif 67.40 <= t < 71.20:
        prog, a = 1.0, fade(t, 67.40, 71.20, 0.25, 0.60) * 0.70
    elif 462.60 <= t < 465.40:
        prog, a = 1.0, fade(t, 462.60, 465.40, 0.25, 0.45) * 0.75
    else:
        return
    ridge_path.D = D
    pts = [pt(lo, -la * 1.4) for lo, la in ridge_path()]
    draw_progressive_route(im, pts, prog, COL_MEASURE, 24, 0.32 * a)
    draw_progressive_route(im, pts, prog, COL_MEASURE, 6, 0.92 * a)

# ---------------- Natural Earth countries, borders & spoken states ----------------
NAMES = ['Michigan', 'Ohio', 'New York', 'Pennsylvania', 'Wisconsin', 'Minnesota', 'Illinois', 'Indiana', 'Ontario', 'Quebec']
CANADA_IDS = (9, 10, 31)
STATE_CUES = [
    ('Ontario',  12.80, 19.45),
    ('Michigan', 37.80, 42.40),
    ('Ontario',  38.50, 42.40),
    ('Wisconsin',197.20, 204.20),
    ('Michigan', 188.60, 194.20),
]

SPOTS = {
    'UNITED STATES': [(-90.3, 44.6), (-85.6, 40.9), (-84.9, 43.6), (-83.9, 44.4), (-77.6, 42.6),
                      (-84.6, 40.9), (-83.5, 43.0), (-77.0, 43.05), (-83.6, 41.2), (-88.8, 46.3), (-89.2, 43.5)],
    'CANADA':        [(-85.2, 49.0), (-80.2, 46.9), (-81.3, 44.2), (-81.6, 43.0), (-78.6, 44.6),
                      (-82.2, 42.35), (-81.2, 42.95), (-79.3, 44.2), (-81.45, 44.2), (-87.2, 49.1), (-81.3, 45.0)],
    'Michigan':      [(-85.0, 43.6), (-83.9, 44.3), (-84.0, 42.5), (-85.6, 44.3), (-83.75, 44.5), (-83.6, 43.9)],
    'Ohio':          [(-82.8, 40.9), (-83.3, 41.35), (-82.2, 41.2)],
    'New York':      [(-76.6, 42.9), (-78.3, 42.6), (-79.2, 42.3), (-77.5, 43.0)],
    'Pennsylvania':  [(-78.6, 41.3), (-79.9, 41.8), (-80.2, 42.0)],
    'Wisconsin':     [(-88.8, 43.7), (-88.4, 43.2), (-88.6, 44.2)],
    'Ontario':       [(-81.45, 44.2), (-80.8, 43.6), (-81.5, 44.0), (-80.5, 46.6), (-82.2, 42.4)],
}
LAKE_SPOTS = {
    'Superior': (-87.6, 47.7),
    'Michigan': (-87.0, 43.2),
    'Huron':    (-82.4, 44.6),
    'Erie':     (-81.2, 42.15),
    'Ontario':  (-77.8, 43.65),
}

@lru_cache(None)
def geo():
    R = c.imread('regions.png', 0)
    z = np.load('border.npz')
    return R, np.split(z['pts'], z['n'])

def countries(im, t, w, x, y, L, p, A, level, D, pt):
    h = im.shape[0]
    R, lines = geo()
    mx, my = screen_to_data(w, h, x, y, L, p, A)
    lab = c.remap(R, mx, my, c.INTER_NEAREST)
    d = c.remap(D.astype(np.float32), mx, my, c.INTER_LINEAR) * 0.01
    land = d <= max(0.0, min(level, 0.05))
    can = np.isin(lab, CANADA_IDS)
    border_boost = 1.0 + 0.45 * fade(t, 100.5, 102.5, 0.4, 0.3)
    for m, col in (((lab > 0) & ~can & land, (128, 58, 88)), (can & land, (168, 112, 44))):
        im[m] = (im[m] * (1.0 - 0.40 * border_boost) + np.array(col) * 0.40 * border_boost).astype(np.uint8)
    for name, a, b in STATE_CUES:
        k = fade(t, a, b, 0.45, 0.35)
        if k <= 0:
            continue
        m = ((lab == NAMES.index(name) + 1) & land).astype(np.uint8)
        col = (226, 140, 60) if name == 'Ontario' else (196, 70, 110)
        tint(im, m, col, 0.42 * k, 0)
        cs, _ = c.findContours(m, c.RETR_LIST, c.CHAIN_APPROX_SIMPLE)
        o = im.copy()
        c.drawContours(o, cs, -1, (255, 236, 200), max(1, w // 800), c.LINE_AA)
        c.addWeighted(o, 0.70 * k, im, 1.0 - 0.70 * k, 0, dst=im)
    polys = [np.int32([pt(lo, -la * 1.4) for lo, la in l]) for l in lines]
    c.polylines(im, polys, False, (20, 26, 30), max(4, w // 170), c.LINE_AA)
    c.polylines(im, polys, False, (250, 250, 244), max(2, w // 340), c.LINE_AA)

def names(im, t, w, pt, counter_active=False):
    o = OverlayCanvas(w, im.shape[0])
    h = im.shape[0]
    used = []
    def place(text, spots, size, col, a, weight='heavy'):
        for lo, la in spots:
            X, Y = pt(lo, -la * 1.4)
            half = len(text) * size * 0.36 * w / 1920.0
            if not (half + 0.03 * w < X < w - half - 0.03 * w and 0.09 * h < Y < 0.91 * h):
                continue
            if counter_active and X - half < 0.34 * w and Y > 0.64 * h:
                continue
            if any(abs(X - ux) < half + uh + 14 and abs(Y - uy) < 0.095 * h for ux, uy, uh in used):
                continue
            used.append((X, Y, half))
            o.text(text, X, Y, size, weight, col, a)
            return
    for name, a, b in STATE_CUES:
        k = fade(t, a, b, 0.45, 0.35)
        if k > 0:
            place(name.upper(), SPOTS[name], 48, COL_PRIMARY, k)
    boost = fade(t, 100.5, 102.5, 0.4, 0.3)
    for name in ('UNITED STATES', 'CANADA'):
        place('USA' if boost > 0.5 and name == 'UNITED STATES' else name,
              SPOTS[name], 48 + 20 * boost, (255, 246, 222), 0.85)
    im[:] = o.composite(im)


# ---------------- Shared Dark-Slate Studio Canvas (EXACT Part 1 V4 palette!) ----------------
def canvas(w, h):
    g = np.linspace(0, 1, h)[:, None]
    col = (np.array([10, 20, 32]) * (1 - g) + np.array([34, 54, 72]) * g).astype(np.uint8)
    return np.repeat(col[:, None], w, 1).copy()

def _vertical_gradient(h, w, top_rgb, bot_rgb):
    g = np.linspace(0.0, 1.0, max(1, h), dtype=np.float32)[:, None, None]
    t = np.array(top_rgb, dtype=np.float32)[None, None, :]
    b = np.array(bot_rgb, dtype=np.float32)[None, None, :]
    return np.broadcast_to(np.clip(t * (1.0 - g) + b * g, 0, 255).astype(np.uint8), (h, w, 3)).copy()


# =============================================================================
# SCENE 1 (00:00.00 - 00:12.78): BIT-EXACT PART 1 V4 CONTINUATION -> ICE LOADING & RETREAT
# =============================================================================
def opening_north_bay_scene(t, w, h):
    """
    Frame 0 (t == 0.0) is 100% BIT-FOR-BIT IDENTICAL to Part 1 V4's final frame:
      v4.uplift_scene(381.166667, w, h) where u == 1.0!
    Then smoothly transitions into the North American ice sheet pressing the land downward
    (1.69s - 6.31s) and retreating to uncover the low North Bay passage (6.94s - 12.78s).
    """
    im = canvas(w, h)
    xs = np.linspace(0, w, 240)
    dome = np.exp(-((xs / w - 0.5) * 3.6) ** 2)

    # Exact bit-for-bit match at t <= 0.05s (includes frame 0 at t=0.0!)
    if t <= 0.001:
        u = 1.0
        for y0, col in ((0.56, (164, 144, 102)), (0.66, (112, 88, 64)), (0.77, (76, 58, 50)), (0.88, (48, 40, 40))):
            yy = h * (y0 - 0.13 * u * dome)
            c.fillPoly(im, [np.int32(np.r_[np.c_[xs, yy], [[w, h], [0, h]]])], col, c.LINE_AA)
        c.polylines(im, [np.int32(np.c_[xs, np.full_like(xs, h * 0.56)])], False, (170, 184, 196), max(1, w // 960))
        for d in (-0.13, 0, 0.13):
            c.arrowedLine(im, (int(w * (0.5 + d)), int(h * 0.93)),
                          (int(w * (0.5 + d)), int(h * (0.80 - 0.14 * u))),
                          COL_MEASURE, max(3, w // 200), c.LINE_AA, tipLength=0.25)
        o = OverlayCanvas(w, h)
        o.text('NORTH BAY, ONTARIO', w * 0.5, h * 0.17, 72, 'heavy', COL_PRIMARY, 1)
        return o.composite(im)

    # Seamless evolution for t > 0:
    # 0.00 -> 1.50: lifted dome (+1.0) relaxes to flat (0.0), upward arrows fade smoothly
    # 1.80 -> 6.31: ice sheet descends & presses crust downward to -1.15 * dome
    # 6.94 -> 10.60: ice sheet retreats leftward, leaving depressed low passage!
    relax = ss(t, 0.05, 1.55)
    press = ss(t, 2.20, 6.20)
    retreat = ss(t, 6.94, 10.50)

    # Net vertical dome factor: +1.0 at t=0 -> 0.0 at t=1.55 -> -1.10 at t=6.20 (stays depressed at -1.05 when ice leaves)
    u_dome = (1.0 - relax) - 1.10 * press + 0.06 * retreat

    # Draw ice sheet ABOVE the strata (between t=1.65 and t=10.60)
    ice_appear = ss(t, 1.65, 3.60)
    if ice_appear > 0.01 and retreat < 0.995:
        front = w * (1.05 - 1.15 * retreat)
        ix = xs[xs <= front]
        if len(ix) > 2:
            bed_i = h * (0.56 - 0.13 * u_dome * np.exp(-((ix / w - 0.5) * 3.6) ** 2))
            edge_taper = np.sqrt(np.clip((front - ix) / (w * 0.35), 0.0, 1.0)) if retreat > 0.01 else 1.0
            thick = h * 0.34 * ice_appear * edge_taper * (0.88 + 0.12 * np.cos((ix / w - 0.5) * 3.2))
            topl = np.c_[ix, bed_i - thick - h * 0.005 * np.sin(ix / w * 55)]
            c.fillPoly(im, [np.int32(np.r_[topl, np.c_[ix, bed_i + h * 0.04][::-1]])], (192, 220, 238), c.LINE_AA)
            for k_b in (0.30, 0.58, 0.82):
                c.polylines(im, [np.int32(np.c_[ix, bed_i - thick * k_b])], False, (156, 192, 220), max(1, w // 640), c.LINE_AA)
            c.polylines(im, [np.int32(topl)], False, (240, 248, 255), max(2, w // 400), c.LINE_AA)

    # Draw the exact 4 strata layers
    for y0, col in ((0.56, (164, 144, 102)), (0.66, (112, 88, 64)), (0.77, (76, 58, 50)), (0.88, (48, 40, 40))):
        yy = h * (y0 - 0.13 * u_dome * dome)
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, yy], [[w, h], [0, h]]])], col, c.LINE_AA)

    # Horizontal baseline at h * 0.56
    c.polylines(im, [np.int32(np.c_[xs, np.full_like(xs, h * 0.56)])], False, (170, 184, 196), max(1, w // 960))

    # Fading upward arrows from Part 1 (0.0 -> 0.70s)
    a_up = 1.0 - ss(t, 0.05, 0.70)
    if a_up > 0.01:
        ov_arr = im.copy()
        for d in (-0.13, 0, 0.13):
            c.arrowedLine(ov_arr, (int(w * (0.5 + d)), int(h * 0.93)),
                          (int(w * (0.5 + d)), int(h * (0.80 - 0.14 * max(0.0, u_dome)))),
                          COL_MEASURE, max(3, w // 200), c.LINE_AA, tipLength=0.25)
        c.addWeighted(ov_arr, a_up, im, 1.0 - a_up, 0, dst=im)

    # Downward weight arrows ("pressing the land beneath it downward" 4.07s - 6.60s)
    a_dn = fade(t, 4.00, 6.75, 0.30, 0.35)
    if a_dn > 0.01:
        ov_dn = im.copy()
        p_dn = ss(t, 4.07, 5.90)
        for d in (-0.13, 0, 0.13):
            x_a = int(w * (0.5 + d))
            c.arrowedLine(ov_dn, (x_a, int(h * 0.34)), (x_a, int(h * (0.48 + 0.14 * p_dn))),
                          COL_MEASURE, max(3, w // 200), c.LINE_AA, tipLength=0.28)
        c.addWeighted(ov_dn, a_dn, im, 1.0 - a_dn, 0, dst=im)

    # Typography
    o = OverlayCanvas(w, h)
    # Keep NORTH BAY, ONTARIO locked at (0.5, 0.17) on frame 0 -> fades out briefly during ice sheet, returns at 10.77s!
    a_nb1 = 1.0 - ss(t, 0.60, 1.35)
    a_nb2 = fade(t, 10.70, 12.75, 0.30, 0.20)
    a_nb = max(a_nb1, a_nb2)
    o.text('NORTH BAY, ONTARIO', w * 0.5, h * 0.17, 72, 'heavy', COL_PRIMARY, a_nb)

    # "NORTH AMERICAN ICE SHEET" (2.34s - 6.50s)
    o.text('NORTH AMERICAN ICE SHEET', w * 0.5, h * 0.17, 64, 'heavy', COL_WATER,
           fade(t, 2.34, 6.55, 0.35, 0.35))

    # "LOW PASSAGE" depth bracket when uncovered (9.22s - 12.70s)
    a_lp = fade(t, 9.22, 12.70, 0.30, 0.20)
    if a_lp > 0.01:
        y_sill = h * (0.56 - 0.13 * u_dome)
        o.measurement_line((w * 0.5, h * 0.56), (w * 0.5, y_sill), progress=ss(t, 9.22, 9.85), alpha=a_lp, color=COL_MEASURE)
        o.text('LOW PASSAGE', w * 0.5, h * 0.44, 52, 'heavy', COL_MEASURE, a_lp)

    return o.composite(im)


# =============================================================================
# SCENE 4 (00:42.50 - 00:59.72): POST-GLACIAL REBOUND LIFTING THE OUTLET
# =============================================================================
def rebound_outlet_scene(t, w, h):
    """
    42.50 - 59.72: Full-screen cutaway of crust rebounding after ice disappears.
    Northern side (right) rebounds faster than southern side (left), lifting the North Bay sill
    so water trapped in the basin (left) begins rising.
    """
    im = canvas(w, h)
    xs = np.linspace(0, w, 240)
    q = xs / w

    # Ice disappears 42.50 -> 46.50
    ice_rem = 1.0 - ss(t, 42.94, 46.40)
    # Crust rises 48.80 -> 59.50; northern side (right, q > 0.5) lifts much faster!
    rise = ss(t, 48.80, 59.40)
    north_tilt = ss(t, 51.48, 59.40)

    sill_bump = np.exp(-((q - 0.62) * 4.5) ** 2)
    basin_dip = np.exp(-((q - 0.26) * 3.8) ** 2)

    # Base crust elevation (lower y = higher elevation)
    # Basin sits on left (q=0.26), North Bay outlet sill at q=0.62
    lift = -0.14 * rise * sill_bump - 0.09 * north_tilt * np.clip((q - 0.35) / 0.65, 0.0, 1.0)
    surface_y = h * (0.64 + 0.14 * basin_dip + 0.06 * (1.0 - rise) * sill_bump + lift)

    # Water retained in the Michigan/Huron basin (left of sill q=0.62) rises as sill lifts!
    sill_idx = int(0.62 * (len(xs) - 1))
    sill_y = surface_y[sill_idx]
    water_y = sill_y + h * 0.015 * (1.0 - ss(t, 56.0, 59.6))
    wx = xs[:sill_idx + 20]
    wy_bed = surface_y[:sill_idx + 20]
    sel = wy_bed > water_y
    if np.sum(sel) > 2:
        wxs = wx[sel]
        w_top = np.full_like(wxs, water_y) + 2.0 * (w / 1920.0) * np.sin(wxs * 0.025 + t * 2.2)
        c.fillPoly(im, [np.int32(np.r_[np.c_[wxs, w_top], np.c_[wxs, wy_bed[sel]][::-1]])], (30, 118, 154), c.LINE_AA)
        c.polylines(im, [np.int32(np.c_[wxs, w_top])], False, (158, 228, 240), max(2, w // 480), c.LINE_AA)

    # Remaining thin ice cap fading off right side (42.50 - 46.40)
    if ice_rem > 0.01:
        ix = xs[q > 0.42]
        ibed = surface_y[q > 0.42]
        ithick = h * 0.22 * ice_rem * np.sqrt(np.clip((ix / w - 0.42) / 0.45, 0.0, 1.0))
        topl = np.c_[ix, ibed - ithick]
        c.fillPoly(im, [np.int32(np.r_[topl, np.c_[ix, ibed + h * 0.03][::-1]])], (192, 220, 238), c.LINE_AA)
        c.polylines(im, [np.int32(topl)], False, (240, 248, 255), max(2, w // 450), c.LINE_AA)

    # Geological strata
    for dy_f, col in ((0.00, (164, 144, 102)), (0.09, (112, 88, 64)), (0.19, (76, 58, 50)), (0.29, (48, 40, 40))):
        yy = surface_y + dy_f * h
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, yy], [[w, h], [0, h]]])], col, c.LINE_AA)

    # Upward rebound arrows (taller in north / right side!)
    a_arr = fade(t, 49.50, 59.65, 0.40, 0.25)
    if a_arr > 0.01:
        ov = im.copy()
        for qx, mult in ((0.46, 0.45), (0.62, 1.00), (0.78, 1.25)):
            ax = int(w * qx)
            len_a = h * (0.06 + 0.14 * rise * mult)
            c.arrowedLine(ov, (ax, int(h * 0.94)), (ax, int(h * 0.94 - len_a)),
                          COL_MEASURE, max(3, w // 200), c.LINE_AA, tipLength=0.25)
        c.addWeighted(ov, a_arr, im, 1.0 - a_arr, 0, dst=im)

    o = OverlayCanvas(w, h)
    o.text('SOUTH · LAKE BASIN', w * 0.22, h * 0.13, 36, 'bold', COL_SECONDARY, fade(t, 47.0, 59.5, 0.4, 0.25))
    o.text('NORTH · NORTH BAY OUTLET', w * 0.72, h * 0.13, 36, 'bold', COL_MEASURE, fade(t, 47.0, 59.5, 0.4, 0.25))
    o.text('CRUST REBOUNDING', w * 0.5, h * 0.26, 62, 'heavy', COL_PRIMARY, fade(t, 49.90, 55.50, 0.35, 0.35))
    o.text('OUTLET RISING', w * 0.65, h * 0.36, 54, 'heavy', COL_MEASURE, fade(t, 56.00, 59.60, 0.30, 0.20))
    return o.composite(im)


# =============================================================================
# SCENE 8 (01:47.86 - 02:25.98): ERIE -> NIAGARA -> ONTARIO ELEVATION PROFILE
# =============================================================================
def erie_ontario_profile_scene(t, w, h):
    """
    107.86 - 145.98: True-scale relative elevation cutaway:
      Lake Erie surface: +571 ft ASL -> y = 0.25h
      Lake Erie floor:   +361 ft ASL (210 ft deep) -> y = 0.344h
      Lake Ontario surf: +245 ft ASL (326 ft below Erie) -> y = 0.396h
      Sea Level:            0 ft ASL -> y = 0.506h
      Lake Ontario floor:-557 ft ASL (802 ft deep) -> y = 0.756h
    Vertical scale: 0.506h / 1128 ft -> ~0.000449 * h per ft (exact proportions!).
    """
    s = w / 1920.0
    im = canvas(w, h)
    xs = np.linspace(0, w, 320)
    q = xs / w

    def elev_to_y(ft_asl):
        return h * (0.506 - ft_asl * 0.000448)

    y_erie_surf = elev_to_y(571.0)    # 0.250h
    y_erie_bot  = elev_to_y(361.0)    # 0.344h
    y_ont_surf  = elev_to_y(245.0)    # 0.396h
    y_sea       = elev_to_y(0.0)      # 0.506h
    y_ont_bot   = elev_to_y(-557.0)   # 0.756h

    # Construct geological terrain profile (Erie left -> Niagara Escarpment middle -> Ontario right)
    ctrl_q = [0.00, 0.05, 0.14, 0.24, 0.33, 0.39, 0.44, 0.49, 0.55, 0.66, 0.78, 0.88, 0.95, 1.00]
    ctrl_ft = [640, 580,  495,  361,  450,  578,  560,  265,  140, -280, -557, -410,  260,  310]
    bed_ft = np.interp(q, ctrl_q, ctrl_ft)
    bed_y = elev_to_y(bed_ft)

    # Lake Erie water (drains smoothly 117.20s -> 121.00s on "With the water removed from Erie")
    erie_drain = ss(t, 117.20, 121.20)
    erie_wl = y_erie_surf + (y_erie_bot - y_erie_surf + 4.0) * erie_drain
    e_mask = (q >= 0.04) & (q <= 0.40) & (bed_y > erie_wl)
    if np.sum(e_mask) > 2:
        ex = xs[e_mask]
        ew = np.full_like(ex, erie_wl) + 1.8 * s * np.sin(ex * 0.03 + t * 2.2)
        c.fillPoly(im, [np.int32(np.r_[np.c_[ex, ew], np.c_[ex, bed_y[e_mask]][::-1]])], (36, 134, 166), c.LINE_AA)
        c.polylines(im, [np.int32(np.c_[ex, ew])], False, (162, 232, 240), max(2, w // 500), c.LINE_AA)

    # Lake Ontario water (always full at +245 ft ASL, depth-graded!)
    o_mask = (q >= 0.48) & (q <= 0.96) & (bed_y > y_ont_surf)
    if np.sum(o_mask) > 2:
        ox = xs[o_mask]
        ow = np.full_like(ox, y_ont_surf) + 1.8 * s * np.sin(ox * 0.028 - t * 2.0)
        # Depth-graded water polygon using mask
        w_poly = np.zeros((h, w), dtype=np.uint8)
        c.fillPoly(w_poly, [np.int32(np.r_[np.c_[ox, ow], np.c_[ox, bed_y[o_mask]][::-1]])], 255)
        y0_w, y1_w = max(0, int(y_ont_surf) - 4), min(h, int(y_ont_bot) + 4)
        wgrad = _vertical_gradient(y1_w - y0_w, w, (40, 138, 168), (10, 44, 78))
        roi_m = w_poly[y0_w:y1_w] > 0
        im[y0_w:y1_w][roi_m] = wgrad[roi_m]
        c.polylines(im, [np.int32(np.c_[ox, ow])], False, (162, 232, 240), max(2, w // 500), c.LINE_AA)

    # Geological strata
    for dy_f, col in ((0.00, (168, 144, 100)), (0.025, (116, 90, 66)), (0.075, (74, 58, 50)), (0.145, (46, 39, 39))):
        yy = bed_y + dy_f * h
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, yy], [[w, h], [0, h]]])], col, c.LINE_AA)

    # Subtle Sea Level reference dashed line (visible once Ontario depth is discussed)
    a_sea = fade(t, 140.0, 145.9, 0.4, 0.25)
    if a_sea > 0.01:
        ov_s = im.copy()
        for ax in range(int(w * 0.48), int(w * 0.96), max(14, w // 55)):
            c.line(ov_s, (ax, int(y_sea)), (ax + w // 120, int(y_sea)), (170, 200, 212), max(1, w // 960), c.LINE_AA)
        c.addWeighted(ov_s, 0.55 * a_sea, im, 1.0 - 0.55 * a_sea, 0, dst=im)

    o = OverlayCanvas(w, h)
    # Lake titles
    o.text('LAKE ERIE', w * 0.23, h * 0.14, 48, 'bold', COL_PRIMARY, fade(t, 108.0, 145.8, 0.35, 0.25))
    o.text('NIAGARA FALLS', w * 0.46, h * 0.19, 34, 'bold', COL_SECONDARY, fade(t, 113.6, 122.5, 0.30, 0.35))
    o.text('LAKE ONTARIO', w * 0.76, h * 0.14, 48, 'bold', COL_PRIMARY, fade(t, 108.0, 145.8, 0.35, 0.25))

    # 111.5s - 122.5s: 326 ft elevation difference between Erie & Ontario surfaces
    a_326 = fade(t, 111.40, 122.80, 0.25, 0.35)
    if a_326 > 0.01:
        bx = w * 0.485
        o.measurement_line((bx, y_erie_surf), (bx, y_ont_surf), progress=ss(t, 111.40, 112.40), alpha=a_326, color=COL_MEASURE)
        # Subtle dashed extension from Erie surface right to bracket
        o.dr.line([(w * 0.39, y_erie_surf), (bx, y_erie_surf)], fill=(*COL_MEASURE, int(130 * a_326)), width=max(1, int(2 * s)))
        o.text('326 FT', bx + 26 * s, (y_erie_surf + y_ont_surf) * 0.5, 64, 'heavy', COL_MEASURE,
               fade(t, 112.04, 122.80, 0.20, 0.35), anchor='lm')

    # 127.16s - 145.8s: Horizontal glowing amber line from Erie deepest floor eastward over Ontario!
    if t >= 126.80:
        a_hl = fade(t, 126.80, 145.80, 0.25, 0.25)
        hl_p = ss(t, 127.16, 130.60)
        x_start, x_end = w * 0.24, w * 0.90
        o.measurement_line((x_start, y_erie_bot), (x_end, y_erie_bot), progress=hl_p, alpha=a_hl,
                           color=COL_MEASURE, width_1080=4.5, ticks=False, dots=True)

    # 130.60s - 141.5s: "more than 100 feet above" -> exact 116 FT ABOVE Ontario surface!
    a_116 = fade(t, 130.60, 141.80, 0.25, 0.35)
    if a_116 > 0.01:
        bx = w * 0.65
        o.measurement_line((bx, y_erie_bot), (bx, y_ont_surf), progress=ss(t, 130.60, 131.50), alpha=a_116, color=COL_MEASURE)
        o.text('116 FT ABOVE', bx + 24 * s, (y_erie_bot + y_ont_surf) * 0.5 - 12 * s, 54, 'heavy', COL_MEASURE,
               fade(t, 131.01, 141.80, 0.20, 0.35), anchor='lm')

    # 142.50s - 145.8s: "another 800 feet below that" -> 802 FT DEEP!
    a_800 = fade(t, 142.50, 145.85, 0.25, 0.20)
    if a_800 > 0.01:
        bx = w * 0.78
        o.measurement_line((bx, y_ont_surf), (bx, y_ont_bot), progress=ss(t, 142.80, 144.10), alpha=a_800, color=COL_WATER)
        o.text('802 FT DEEP', bx - 28 * s, (y_ont_surf + y_ont_bot) * 0.52, 62, 'heavy', COL_WATER,
               fade(t, 143.69, 145.85, 0.18, 0.20), anchor='rm')

    return o.composite(im)


# =============================================================================
# SCENE 10 (02:50.86 - 03:05.38): ROCHESTER BASIN — 560 FT BELOW SEA LEVEL & ATLANTIC FLOOD
# =============================================================================
def rochester_sea_level_scene(t, w, h):
    s = w / 1920.0
    im = canvas(w, h)
    xs = np.linspace(0, w, 260)
    q = xs / w

    y_sea = h * 0.34
    y_bot = h * 0.80
    # Basin floor dipping to -560 ft below sea level (y_bot)
    basin = np.exp(-((q - 0.48) * 3.6) ** 2)
    bed_y = h * (0.27 + 0.53 * basin + 0.008 * np.sin(q * 34))

    # Seawater rushes in from Atlantic (right side) at 178.62s - 184.50s!
    flood = ss(t, 179.20, 184.50)
    if flood > 0.01:
        wl = y_bot - (y_bot - y_sea) * flood
        sel = bed_y > wl
        if np.sum(sel) > 2:
            wx = xs[sel]
            wt = np.full_like(wx, wl) + 2.5 * s * np.sin(wx * 0.025 - t * 3.2)
            w_poly = np.zeros((h, w), dtype=np.uint8)
            c.fillPoly(w_poly, [np.int32(np.r_[np.c_[wx, wt], np.c_[wx, bed_y[sel]][::-1]])], 255)
            y0_w, y1_w = max(0, int(wl) - 4), min(h, int(y_bot) + 4)
            wgrad = _vertical_gradient(y1_w - y0_w, w, (34, 128, 166), (8, 40, 74))
            im[y0_w:y1_w][w_poly[y0_w:y1_w] > 0] = wgrad[w_poly[y0_w:y1_w] > 0]
            c.polylines(im, [np.int32(np.c_[wx, wt])], False, (150, 226, 242), max(2, w // 460), c.LINE_AA)

    for dy_f, col in ((0.00, (166, 142, 98)), (0.025, (114, 88, 64)), (0.07, (72, 56, 48)), (0.14, (46, 39, 39))):
        yy = bed_y + dy_f * h
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, yy], [[w, h], [0, h]]])], col, c.LINE_AA)

    # Dashed sea level line across full screen
    for ax in range(int(w * 0.05), int(w * 0.95), max(16, w // 52)):
        c.line(im, (ax, int(y_sea)), (ax + w // 110, int(y_sea)), COL_MEASURE, max(2, w // 640), c.LINE_AA)

    o = OverlayCanvas(w, h)
    o.text('ROCHESTER BASIN · LAKE ONTARIO', w * 0.5, h * 0.11, 50, 'bold', COL_PRIMARY, fade(t, 171.0, 185.2, 0.35, 0.25))
    o.text('SEA LEVEL · ATLANTIC OCEAN', w * 0.94, y_sea - 34 * s, 34, 'bold', COL_MEASURE, fade(t, 171.2, 185.2, 0.35, 0.25), anchor='rm')

    # -560 ft depth bracket
    a_d = fade(t, 171.2, 185.2, 0.30, 0.25)
    o.measurement_line((w * 0.48, y_sea), (w * 0.48, y_bot), progress=ss(t, 171.2, 172.3), alpha=a_d, color=COL_MEASURE)
    o.text('560 FT BELOW SEA LEVEL', w * 0.51, (y_sea + y_bot) * 0.52, 56, 'heavy', COL_MEASURE, a_d, anchor='lm')

    if flood > 0.08:
        o.text('ATLANTIC SEAWATER', w * 0.26, y_sea + 68 * s, 44, 'heavy', COL_WATER, fade(t, 180.5, 185.2, 0.30, 0.25))

    return o.composite(im)


# =============================================================================
# SCENE 13 (03:59.90 - 04:49.18): DIFFERENTIAL GLACIAL EROSION CUTAWAY
# =============================================================================
def glacial_erosion_scene(t, w, h):
    """
    239.90 - 289.18: Hard resistant vs soft erodible bedrock -> glacier abrasion -> subglacial plucking -> carved valleys.
    """
    s = w / 1920.0
    im = canvas(w, h)
    xs = np.linspace(0, w, 280)
    q = xs / w

    # Soft zone sits in center (0.30 < q < 0.70); hard resistant platforms on left & right
    soft_zone = np.exp(-((q - 0.50) * 4.4) ** 2)
    carve1 = ss(t, 264.5, 272.0)   # abrasion
    carve2 = ss(t, 274.0, 279.0)   # plucking
    carve3 = ss(t, 280.0, 287.5)   # repeated glaciations deepening & widening

    widen = np.exp(-((q - 0.50) * (4.4 - 1.1 * carve3)) ** 2)
    base_surf = h * (0.48 - 0.02 * np.cos(q * 8.0))
    bed_y = base_surf + h * (0.10 * carve1 * soft_zone + 0.09 * carve2 * soft_zone + 0.16 * carve3 * widen)

    # Glacier advances across (260.2s -> 266.0s), holds while carving, retreats (283.5s -> 288.2s)
    adv = ss(t, 260.2, 265.5)
    ret = ss(t, 283.8, 288.4)
    ice_thick_f = adv * (1.0 - ret)

    # Draw layered bedrock strata (clipped beneath bed_y)
    # Alternating hard resistant limestone (slate-gray-tan) and soft erodible shale (warm brown)
    strata_defs = [
        (0.00, 0.08, (148, 138, 122), True),   # Hard caprock
        (0.08, 0.17, (132, 92, 66),   False),  # Soft shale
        (0.17, 0.25, (138, 132, 120), True),   # Hard limestone
        (0.25, 0.36, (112, 78, 58),   False),  # Soft shale
        (0.36, 0.56, (72, 66, 64),    True),   # Deep basement
    ]
    hl_hard = fade(t, 254.6, 257.5, 0.30, 0.35)
    hl_soft = fade(t, 257.5, 260.3, 0.30, 0.35)

    for d0, d1, col, is_hard in strata_defs:
        top_l = np.maximum(bed_y, base_surf + d0 * h + h * 0.012 * np.sin(q * 18))
        bot_l = np.maximum(bed_y, base_surf + d1 * h + h * 0.012 * np.sin(q * 18))
        if d1 > 0.50:
            bot_l = np.full_like(xs, h)
        use_col = col
        if is_hard and hl_hard > 0.01:
            use_col = tuple(int(c0 * (1 - 0.45 * hl_hard) + c1 * 0.45 * hl_hard) for c0, c1 in zip(col, (235, 225, 198)))
        elif (not is_hard) and hl_soft > 0.01:
            use_col = tuple(int(c0 * (1 - 0.50 * hl_soft) + c1 * 0.50 * hl_soft) for c0, c1 in zip(col, COL_MEASURE))
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, top_l], np.c_[xs, bot_l][::-1]])], use_col, c.LINE_AA)

    # Glacier body + scraping rock fragments + subglacial pressurized water & plucked blocks
    if ice_thick_f > 0.01:
        front_x = w * (1.10 * adv) if ret < 0.01 else w * (1.10 - 1.15 * ret)
        ix = xs[xs <= front_x]
        if len(ix) > 2:
            ibed = np.interp(ix, xs, bed_y)
            taper = np.sqrt(np.clip((front_x - ix) / (w * 0.25), 0.0, 1.0))
            ithick = h * 0.30 * taper * (0.9 + 0.1 * np.sin(ix / w * 14 - t * 1.4))
            topl = np.c_[ix, ibed - ithick]
            c.fillPoly(im, [np.int32(np.r_[topl, np.c_[ix, ibed][::-1]])], (188, 218, 238), c.LINE_AA)
            for k_b in (0.32, 0.62):
                c.polylines(im, [np.int32(np.c_[ix, ibed - ithick * k_b])], False, (150, 190, 220), max(1, w // 640), c.LINE_AA)
            c.polylines(im, [np.int32(topl)], False, (240, 248, 255), max(2, w // 420), c.LINE_AA)

            # Embedded rock fragments scraping along glacier base (265.0s - 284.0s)
            if t >= 265.0:
                for i in range(28):
                    rx = ((i * 0.073 + (t - 265.0) * 0.085) % 1.0) * front_x
                    ry = float(np.interp(rx, xs, bed_y)) - 8 * s
                    c.circle(im, (int(rx), int(ry)), max(2, int(6 * s)), (74, 62, 52), -1, c.LINE_AA)

            # Pressurized meltwater & plucked bedrock blocks (270.8s - 279.8s)
            a_pl = fade(t, 270.8, 279.8, 0.35, 0.35)
            if a_pl > 0.01:
                ov_p = im.copy()
                # Cyan meltwater veins at base
                px_v = xs[(q > 0.32) & (q < 0.68)]
                py_v = np.interp(px_v, xs, bed_y)
                c.polylines(ov_p, [np.int32(np.c_[px_v, py_v])], False, (86, 214, 236), max(3, int(6 * s)), c.LINE_AA)
                # Plucked angular rock blocks lifted and carried rightward
                lift_p = ss(t, 275.0, 279.0)
                for i in range(5):
                    bx = w * (0.38 + i * 0.055 + 0.14 * lift_p)
                    by = float(np.interp(bx, xs, bed_y)) - h * (0.01 + 0.08 * lift_p)
                    bs = int(14 * s)
                    c.rectangle(ov_p, (int(bx - bs), int(by - bs * 0.7)), (int(bx + bs), int(by + bs * 0.7)), (118, 86, 64), -1)
                    c.rectangle(ov_p, (int(bx - bs), int(by - bs * 0.7)), (int(bx + bs), int(by + bs * 0.7)), (215, 195, 165), max(1, int(2 * s)))
                c.addWeighted(ov_p, a_pl, im, 1.0 - a_pl, 0, dst=im)

    # Crisp surface highlight along carved valley rim
    c.polylines(im, [np.int32(np.c_[xs, bed_y])], False, (206, 186, 146), max(2, w // 480), c.LINE_AA)

    o = OverlayCanvas(w, h)
    o.text('HARD · RESISTANT ROCK', w * 0.22, h * 0.16, 46, 'heavy', COL_PRIMARY, hl_hard)
    o.text('SOFT · ERODIBLE ROCK', w * 0.50, h * 0.16, 46, 'heavy', COL_MEASURE, hl_soft)
    o.text('GLACIAL ABRASION', w * 0.50, h * 0.13, 56, 'heavy', COL_WATER, fade(t, 265.5, 270.3, 0.30, 0.30))
    o.text('PRESSURIZED WATER & PLUCKING', w * 0.50, h * 0.13, 52, 'heavy', COL_WATER, fade(t, 271.2, 279.2, 0.30, 0.30))
    o.text('RESISTANT CLIFFS & RIDGES', w * 0.18, h * 0.34, 38, 'bold', COL_PRIMARY, fade(t, 284.0, 288.9, 0.35, 0.25))
    o.text('WIDENED & DEEPENED VALLEY', w * 0.50, h * 0.16, 52, 'heavy', COL_MEASURE, fade(t, 281.5, 288.9, 0.35, 0.25))
    return o.composite(im)


# =============================================================================
# SCENE 16 (05:45.94 - 06:21.66): MIDCONTINENT RIFT — >1 BILLION YEARS AGO
# =============================================================================
def midcontinent_rift_scene(t, w, h):
    s = w / 1920.0
    im = canvas(w, h)
    xs = np.linspace(0, w, 280)
    q = xs / w

    spread = ss(t, 353.5, 362.0)
    magma  = ss(t, 358.5, 363.5) * (1.0 - ss(t, 372.5, 375.5))
    tilt   = ss(t, 375.5, 380.8)
    erode  = ss(t, 378.0, 381.4)

    rift_dip = np.exp(-((q - 0.50) * (3.6 - 0.7 * spread)) ** 2)
    bed_y = h * (0.48 + 0.18 * spread * rift_dip + 0.012 * np.sin(q * 19) + tilt * (q - 0.5) * 0.28)

    # Lower mantle magma chamber glow beneath thinning crust
    mantle_y = h * (0.86 - 0.14 * spread * rift_dip)
    c.fillPoly(im, [np.int32(np.r_[np.c_[xs, bed_y], [[w, h], [0, h]]])], (58, 46, 44), c.LINE_AA)
    for dy_f, col in ((0.06, (88, 66, 56)), (0.13, (72, 54, 48)), (0.21, (54, 42, 40))):
        yy = bed_y + dy_f * h
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, yy], [[w, h], [0, h]]])], col, c.LINE_AA)

    # Glowing mantle & rising magma fissure
    if magma > 0.01:
        ov_m = im.copy()
        c.fillPoly(ov_m, [np.int32(np.r_[np.c_[xs, mantle_y], [[w, h], [0, h]]])], (235, 92, 28), c.LINE_AA)
        # Central molten fissure conduit rising to rift floor
        fiss_top = float(np.interp(w * 0.5, xs, bed_y))
        fiss_bot = h
        pts_f = [(int(w * (0.5 + 0.012 * sin(j * 0.7 + t * 2.5))), int(fiss_top + (fiss_bot - fiss_top) * j / 16.0)) for j in range(17)]
        c.polylines(ov_m, [np.int32(pts_f)], False, (255, 142, 42), max(4, int(18 * s * magma)), c.LINE_AA)
        c.polylines(ov_m, [np.int32(pts_f)], False, (255, 224, 118), max(2, int(7 * s * magma)), c.LINE_AA)
        c.addWeighted(ov_m, min(1.0, 0.90 * magma), im, 1.0 - min(1.0, 0.90 * magma), 0, dst=im)

    # Repeated basaltic lava flood layers stacking inside the rift (362.0s -> 372.0s)
    for j in range(8):
        g_l = ss(t, 362.0 + j * 1.10, 364.2 + j * 1.10)
        if g_l <= 0.01:
            continue
        cool = ss(t, 363.2 + j * 1.10, 367.5 + j * 1.10)
        layer_w = np.clip(1.0 - np.abs(q - 0.50) * (3.2 / max(0.08, g_l)), 0.0, 1.0)
        y_base = bed_y - j * h * 0.022 * rift_dip
        y_top  = y_base - h * 0.026 * layer_w
        # Smooth cooling from glowing lava orange to dark volcanic basalt
        col_l = (
            int(250 * (1 - cool) + (78 + j * 4) * cool),
            int(128 * (1 - cool) + (68 + j * 3) * cool),
            int(38  * (1 - cool) + (66 + j * 3) * cool),
        )
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, y_top], np.c_[xs, y_base + 4][::-1]])], col_l, c.LINE_AA)

    # Erosion bevel plane slicing top of tilted volcanic layers (378.0s - 381.5s)
    if erode > 0.01:
        sky_cut = int(h * (0.44 + 0.04 * erode))
        bg_top = canvas(w, h)
        im[:sky_cut] = c.addWeighted(bg_top[:sky_cut], erode, im[:sky_cut], 1.0 - erode, 0)
        c.line(im, (0, sky_cut), (w, sky_cut), (210, 198, 174), max(2, int(3 * s * erode)), c.LINE_AA)

    # Opposing continental stretching arrows (353.5s - 361.5s)
    a_str = fade(t, 353.5, 361.5, 0.35, 0.40)
    if a_str > 0.01:
        ov_a = im.copy()
        ay = int(h * 0.36)
        c.arrowedLine(ov_a, (int(w * 0.42), ay), (int(w * (0.28 - 0.06 * spread)), ay), COL_MEASURE, max(3, w // 200), c.LINE_AA, tipLength=0.25)
        c.arrowedLine(ov_a, (int(w * 0.58), ay), (int(w * (0.72 + 0.06 * spread)), ay), COL_MEASURE, max(3, w // 200), c.LINE_AA, tipLength=0.25)
        c.addWeighted(ov_a, a_str, im, 1.0 - a_str, 0, dst=im)

    o = OverlayCanvas(w, h)
    o.text('> 1 BILLION YEARS AGO', w * 0.5, h * 0.13, 68, 'heavy', COL_PRIMARY, fade(t, 349.0, 354.8, 0.30, 0.35))
    o.text('MIDCONTINENT RIFT', w * 0.5, h * 0.23, 46, 'bold', COL_MEASURE, fade(t, 350.5, 360.5, 0.35, 0.35))
    o.text('VOLCANIC LAVA FLOWS', w * 0.5, h * 0.15, 56, 'heavy', COL_MEASURE, fade(t, 363.6, 371.6, 0.35, 0.35))
    o.text('TILTED & ERODED LAYERS', w * 0.5, h * 0.15, 56, 'heavy', COL_PRIMARY, fade(t, 377.4, 381.5, 0.30, 0.20))
    return o.composite(im)


# =============================================================================
# SCENE 17 (06:42.58 - 06:58.84): LAKE SUPERIOR ELEVATION & 1,332 FT DEPTH PROFILE
# =============================================================================
def superior_sea_level_scene(t, w, h):
    """
    402.58 - 418.84:
      Superior surface: +600 ft ASL -> y = 0.22h
      Sea Level:           0 ft ASL -> y = 0.48h
      Superior floor:   -732 ft ASL (1,332 ft deep) -> y = 0.80h
    """
    s = w / 1920.0
    im = canvas(w, h)
    xs = np.linspace(0, w, 280)
    q = xs / w

    y_surf = h * 0.22
    y_sea  = h * 0.48
    y_bot  = h * 0.80

    # Deep asymmetric Superior basin reaching 1,332 ft below surface
    basin = np.exp(-((q - 0.54) * 3.4) ** 2) * 0.82 + np.exp(-((q - 0.32) * 4.8) ** 2) * 0.35
    basin = basin / basin.max()
    bed_y = h * (0.19 + (0.80 - 0.19) * basin + 0.008 * np.sin(q * 28))

    # Draining animation (406.8s -> 414.5s) showing scale down to deepest recorded point
    drain = ss(t, 406.8, 415.0)
    wl = y_surf + (y_bot - y_surf) * 0.94 * drain
    sel = bed_y > wl
    if np.sum(sel) > 2:
        wx = xs[sel]
        wt = np.full_like(wx, wl) + 2.0 * s * np.sin(wx * 0.025 + t * 2.2)
        w_poly = np.zeros((h, w), dtype=np.uint8)
        c.fillPoly(w_poly, [np.int32(np.r_[np.c_[wx, wt], np.c_[wx, bed_y[sel]][::-1]])], 255)
        y0_w, y1_w = max(0, int(wl) - 4), min(h, int(y_bot) + 4)
        wgrad = _vertical_gradient(y1_w - y0_w, w, (38, 134, 168), (8, 36, 70))
        im[y0_w:y1_w][w_poly[y0_w:y1_w] > 0] = wgrad[w_poly[y0_w:y1_w] > 0]
        c.polylines(im, [np.int32(np.c_[wx, wt])], False, (162, 232, 240), max(2, w // 480), c.LINE_AA)

    for dy_f, col in ((0.00, (162, 138, 98)), (0.025, (110, 86, 62)), (0.07, (70, 56, 48)), (0.14, (44, 38, 38))):
        yy = bed_y + dy_f * h
        c.fillPoly(im, [np.int32(np.r_[np.c_[xs, yy], [[w, h], [0, h]]])], col, c.LINE_AA)

    # Dashed original waterline (+600 ft) & dashed Sea Level (0 ft)
    for ax in range(int(w * 0.06), int(w * 0.94), max(14, w // 55)):
        c.line(im, (ax, int(y_surf)), (ax + w // 125, int(y_surf)), (170, 218, 228), max(1, w // 800), c.LINE_AA)
        c.line(im, (ax, int(y_sea)), (ax + w // 110, int(y_sea)), COL_MEASURE, max(2, w // 640), c.LINE_AA)

    o = OverlayCanvas(w, h)
    o.text('LAKE SUPERIOR', w * 0.5, h * 0.10, 54, 'heavy', COL_PRIMARY, fade(t, 402.7, 418.7, 0.30, 0.25))
    o.text('SEA LEVEL · ATLANTIC OCEAN', w * 0.94, y_sea - 32 * s, 32, 'bold', COL_MEASURE, fade(t, 404.2, 418.7, 0.30, 0.25), anchor='rm')

    # +600 ft above sea level (404.68s)
    a_600 = fade(t, 404.5, 418.7, 0.25, 0.25)
    o.measurement_line((w * 0.16, y_surf), (w * 0.16, y_sea), progress=ss(t, 404.5, 405.6), alpha=a_600, color=COL_PRIMARY)
    o.text('+600 FT', w * 0.185, (y_surf + y_sea) * 0.5, 56, 'heavy', COL_PRIMARY, a_600, anchor='lm')

    # 1,332 ft total depth (410.00s)
    if t >= 409.5:
        a_1332 = fade(t, 409.5, 418.7, 0.25, 0.25)
        o.measurement_line((w * 0.54, y_surf), (w * 0.54, y_bot), progress=ss(t, 409.5, 411.2), alpha=a_1332, color=COL_WATER)
        o.text('1,332 FT', w * 0.515, h * 0.37, 68, 'heavy', COL_WATER, fade(t, 410.0, 418.7, 0.20, 0.25), anchor='rm')

    # > 700 ft below Atlantic Ocean (415.35s)
    if t >= 415.0:
        a_700 = fade(t, 415.0, 418.7, 0.25, 0.20)
        o.measurement_line((w * 0.64, y_sea), (w * 0.64, y_bot), progress=ss(t, 415.0, 416.2), alpha=a_700, color=COL_MEASURE)
        o.text('> 700 FT BELOW', w * 0.665, (y_sea + y_bot) * 0.54, 46, 'heavy', COL_MEASURE, a_700, anchor='lm')

    return o.composite(im)


# =============================================================================
# SCENE 18 (07:17.86 - 07:23.62): VOLUME COMPARISON — SUPERIOR vs OTHER FOUR COMBINED
# =============================================================================
def superior_volume_scene(t, w, h):
    """
    EXACT Part 1 V4 dark-studio translucent glass vessel design!
    Left:  Lake Superior (2,900 mi^3) -> full column height
    Right: Other Four Combined (2,539 mi^3 = Michigan 1,180 + Huron 850 + Ontario 393 + Erie 116)
    """
    s = w / 1920.0
    im = _vertical_gradient(h, w, (12, 20, 28), (18, 30, 42))
    floor_y = int(h * 0.79)
    im[floor_y:] = _vertical_gradient(h - floor_y, w, (14, 24, 34), (8, 14, 20))
    c.line(im, (int(w * 0.10), floor_y), (int(w * 0.90), floor_y), (42, 62, 76), max(1, int(round(2 * s))), c.LINE_AA)

    col_w = (int(w * 0.20) // 2) * 2
    max_h = int(h * 0.56)                # 2,900 mi^3
    other_h = int(round(max_h * 2539.0 / 2900.0))
    cx_s = int(w * 0.30)
    cx_o = int(w * 0.68)

    def draw_vessel(cx, vessel_h, fill_frac, col_top, col_bot, alpha=1.0, dividers=None):
        if alpha <= 0.01:
            return
        x0, x1 = cx - col_w // 2, cx + col_w // 2
        y_bot, y_top = floor_y, floor_y - vessel_h

        ov = im.copy()
        ref_h = int(min(vessel_h * 0.20, h - floor_y - 10))
        if ref_h > 4 and fill_frac > 0.01:
            c.rectangle(ov, (x0, y_bot + 2), (x1, y_bot + ref_h), col_bot, -1)
            c.addWeighted(ov, 0.18 * alpha, im, 1.0 - 0.18 * alpha, 0, dst=im)

        ov = im.copy()
        c.rectangle(ov, (x0, y_top), (x1, y_bot), (28, 46, 60), -1)
        c.addWeighted(ov, 0.35 * alpha, im, 1.0 - 0.35 * alpha, 0, dst=im)

        fh = int(round(vessel_h * max(0.0, min(1.0, fill_frac))))
        if fh > 2:
            wy0 = y_bot - fh
            wgrad = _vertical_gradient(fh, x1 - x0, col_top, col_bot)
            roi = im[wy0:y_bot, x0:x1].astype(np.float32)
            im[wy0:y_bot, x0:x1] = np.clip(roi * (1.0 - 0.82 * alpha) + wgrad.astype(np.float32) * (0.82 * alpha), 0, 255).astype(np.uint8)

            el_h = max(4, int(round(11 * s)))
            ov2 = im.copy()
            c.ellipse(ov2, (cx, wy0), (col_w // 2, el_h), 0, 0, 360, (142, 232, 240), -1, c.LINE_AA)
            c.addWeighted(ov2, 0.65 * alpha, im, 1.0 - 0.65 * alpha, 0, dst=im)
            c.ellipse(im, (cx, wy0), (col_w // 2, el_h), 0, 0, 360, (205, 246, 250), max(1, int(round(2 * s))), c.LINE_AA)

            ov3 = im.copy()
            c.rectangle(ov3, (x0 + int(12 * s), wy0), (x0 + int(24 * s), y_bot), (220, 245, 250), -1)
            c.addWeighted(ov3, 0.16 * alpha, im, 1.0 - 0.16 * alpha, 0, dst=im)

        if dividers:
            for frac in dividers:
                ty = int(round(y_bot - vessel_h * frac))
                if fill_frac >= frac - 0.01:
                    c.line(im, (x0 + 4, ty), (x1 - 4, ty), (208, 240, 248), max(1, int(round(2 * s))), c.LINE_AA)

        ov5 = im.copy()
        c.rectangle(ov5, (x0, y_top), (x1, y_bot), (165, 200, 214), max(2, int(round(2.5 * s))), c.LINE_AA)
        c.addWeighted(ov5, 0.72 * alpha, im, 1.0 - 0.72 * alpha, 0, dst=im)

    a_sup = ss(t, 437.86, 438.30)
    fill_sup = ss(t, 438.10, 440.10)
    draw_vessel(cx_s, max_h, fill_sup, (44, 166, 198), (12, 64, 108), alpha=a_sup)

    a_oth = ss(t, 440.20, 440.70)
    fill_oth = ss(t, 440.50, 442.70)
    # Stacked fractions inside Other Four (2,539 mi^3): Michigan 1180, Huron 850, Ontario 393, Erie 116
    divs = [1180 / 2539.0, (1180 + 850) / 2539.0, (1180 + 850 + 393) / 2539.0]
    draw_vessel(cx_o, other_h, fill_oth, (56, 178, 198), (18, 86, 122), alpha=a_oth, dividers=divs)

    o = OverlayCanvas(w, h)
    o.text('LAKE SUPERIOR', cx_s, floor_y + int(52 * s), 42, 'bold', COL_PRIMARY, a_sup)
    o.text('2,900 mi³', cx_s, floor_y + int(112 * s), 58, 'heavy', COL_MEASURE, ss(t, 439.2, 439.7))

    o.text('OTHER FOUR COMBINED', cx_o, floor_y + int(52 * s), 40, 'bold', COL_PRIMARY, a_oth)
    o.text('2,539 mi³', cx_o, floor_y + int(112 * s), 58, 'heavy', COL_WATER, ss(t, 441.8, 442.4))

    # Clean labels beside the stacked bands
    band_labels = [
        (0.5 * 1180 / 2539.0, 'Michigan'),
        ((1180 + 425) / 2539.0, 'Huron'),
        ((1180 + 850 + 196) / 2539.0, 'Ontario'),
        ((1180 + 850 + 393 + 58) / 2539.0, 'Erie'),
    ]
    for frac, lbl in band_labels:
        ty = int(round(floor_y - other_h * frac))
        o.text(lbl, cx_o + col_w // 2 + int(24 * s), ty, 30, 'semibold', COL_SECONDARY,
               ss(fill_oth, max(0.0, frac - 0.1), min(1.0, frac + 0.05)), anchor='lm')

    # +361 mi^3 advantage bracket
    a_adv = ss(t, 442.5, 443.1)
    if a_adv > 0.01:
        y_top_s = floor_y - max_h
        y_top_o = floor_y - other_h
        bx = cx_s + col_w // 2 + int(26 * s)
        o.measurement_line((bx, y_top_s), (bx, y_top_o), progress=a_adv, alpha=a_adv, color=COL_MEASURE, dots=False)
        o.text('+361 mi³', bx + int(22 * s), (y_top_s + y_top_o) * 0.5, 40, 'heavy', COL_MEASURE, a_adv, anchor='lm')

    return o.composite(im)


# =============================================================================
# SCENE 20B (08:16.02 - 08:35.98): GLACIAL LAKE CHICAGO HIGHSTAND & BEACH RIDGE
# =============================================================================
def glacial_lake_chicago_scene(t, w, h):
    """
    496.02 - 515.98: Matches Part 1 V4 slope cutaway style!
    Ancient Glacial Lake Chicago stands high on the right -> waves break -> sand/gravel ridge builds ->
    water retreats leaving the raised beach ridge (future Ridge Avenue) dry inland!
    """
    s = w / 1920.0
    im = canvas(w, h)
    xs = np.linspace(0, w, 280)
    q = xs / w

    # Land gently slopes down to Lake Michigan on the right
    shore_hi = 0.36
    base_bed = h * (0.44 + np.where(q < shore_hi, (q - shore_hi) * 0.06, (q - shore_hi) * 0.42))

    # Sand & gravel beach ridge builds at q = 0.36 on 509.50s ("Sediment accumulated... building a raised strip")
    ridge_grow = ss(t, 509.50, 513.80)
    ridge_bump = h * 0.055 * ridge_grow * np.exp(-((q - shore_hi) * 14.0) ** 2)
    bed_y = base_bed - ridge_bump

    # Water stands high (496.0 - 512.0), then retreats downward & right (512.8 - 515.8) leaving ridge dry!
    retreat = ss(t, 512.80, 515.80)
    wl_hi = h * 0.44
    wl_mod = h * 0.61
    wl = wl_hi + (wl_mod - wl_hi) * retreat

    # Draw water on the right
    wave_amp = (4.5 if 503.5 <= t <= 512.5 else 2.2) * s
    wl_curve = wl + wave_amp * np.sin(xs * 0.032 - t * 4.5) + 1.5 * s * np.cos(xs * 0.07 + t * 3.0)
    sel = bed_y > wl_curve
    if np.sum(sel) > 2:
        wx = xs[sel]
        c.fillPoly(im, [np.int32(np.r_[np.c_[wx, wl_curve[sel]], np.c_[wx, bed_y[sel]][::-1]])], (34, 126, 160), c.LINE_AA)
        c.polylines(im, [np.int32(np.c_[wx, wl_curve[sel]])], False, (176, 236, 244), max(2, w // 440), c.LINE_AA)

    # Draw ground & strata
    c.fillPoly(im, [np.int32(np.r_[np.c_[xs, bed_y], [[w, h], [0, h]]])], (92, 74, 58), c.LINE_AA)
    c.fillPoly(im, [np.int32(np.r_[np.c_[xs, bed_y + h * 0.09], [[w, h], [0, h]]])], (62, 50, 44), c.LINE_AA)
    c.polylines(im, [np.int32(np.c_[xs, bed_y])], False, (152, 128, 92), max(3, w // 260), c.LINE_AA)

    # Highlight the accumulated sand & gravel beach ridge in warm golden sand
    if ridge_grow > 0.02:
        rm = (q > shore_hi - 0.10) & (q < shore_hi + 0.10)
        rx = xs[rm]
        c.fillPoly(im, [np.int32(np.r_[np.c_[rx, bed_y[rm]], np.c_[rx, base_bed[rm]][::-1]])], (224, 192, 126), c.LINE_AA)

    # Subtle modern city houses silhouette on far left inland (context for "now surrounded by houses")
    a_h = fade(t, 505.4, 509.5, 0.35, 0.40)
    if a_h > 0.01:
        ov_h = im.copy()
        for hx_f in (0.10, 0.16, 0.22):
            hx = int(w * hx_f)
            hy = int(np.interp(hx, xs, bed_y))
            c.rectangle(ov_h, (hx - int(18 * s), hy - int(28 * s)), (hx + int(18 * s), hy), (138, 114, 96), -1)
            c.fillPoly(ov_h, [np.int32([(hx - int(22 * s), hy - int(28 * s)), (hx + int(22 * s), hy - int(28 * s)), (hx, hy - int(46 * s))])], (110, 74, 62), c.LINE_AA)
        c.addWeighted(ov_h, 0.70 * a_h, im, 1.0 - 0.70 * a_h, 0, dst=im)

    o = OverlayCanvas(w, h)
    o.text('GLACIAL LAKE CHICAGO', w * 0.5, h * 0.13, 60, 'heavy', COL_PRIMARY, fade(t, 496.5, 515.7, 0.35, 0.25))
    o.text('HIGHER ANCIENT WATER LEVEL', w * 0.68, wl_hi - 42 * s, 36, 'bold', COL_WATER, fade(t, 499.7, 512.5, 0.35, 0.35))
    if ridge_grow > 0.15:
        o.text('SAND & GRAVEL RIDGE', w * shore_hi, h * 0.31, 44, 'heavy', COL_MEASURE, fade(t, 510.2, 515.8, 0.30, 0.20))
    return o.composite(im)
