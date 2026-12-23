import cv2 as c
import numpy as np
import ctypes as ct
import sys
from math import *
from typography import smoothstep as ss
import v4_p2

c.setNumThreads(1)
lib = ct.CDLL('./terrain.so')
lib.seed()
D = c.imread('depth.png', -1)
assert D.shape == (4480, 6400)

# Native NOAA Isle Royale shaded relief (from isle.png)
I = c.imread('isle.png', -1).astype('float32') / 60.0 - 500.0
gy, gx = np.gradient(c.GaussianBlur(I, (5, 5), 1))
relief = np.clip((gx + gy) * 5.2, -55, 58)
grid = np.random.default_rng(54).normal(size=I.shape).astype('float32') * 4.5

# BEDROCK EP001 PART 2 V4 — Motivated Word-Synced Shot Table
# (start, mode, x, y, L, pitch, heading, pan_x, zoom_d, rot_d)
# mode: 0 = Great Lakes NOAA Bathymetry, 1 = Chicago / Ridge Avenue 3D Grid
shots = [
    # 00:00.00 - 00:12.78: Dedicated North Bay opening (v4_p2.opening_north_bay_scene)
    (0.00,   0, -79.48, 46.31,  4.2, 0.40, 0.00,  0.00,  0.00, 0.00),
    # 00:12.78 - 00:28.70: North Bay outlet -> Ottawa River -> Low lake levels
    (12.78,  0, -80.40, 45.70,  9.2, 0.24, 0.00,  0.03, -0.04, 0.01),
    (19.58,  0, -84.40, 44.60, 10.2, 0.22, 0.00,  0.00, -0.03, 0.01),
    # 00:28.70 - 00:42.50: Lake Chippewa -> Lake Stanley -> Alpena-Amberley Ridge
    (28.70,  0, -86.80, 44.10,  6.5, 0.26, 0.00,  0.00, -0.04, 0.01),
    (32.45,  0, -82.45, 44.75,  5.8, 0.26, 0.00,  0.00, -0.04, 0.01),
    (35.42,  0, -82.52, 44.58,  3.2, 0.34, 0.08,  0.00, -0.04, 0.02),
    # 00:42.50 - 00:59.72: Dedicated Rebound Outlet Cutaway (v4_p2.rebound_outlet_scene)
    (42.50,  0, -79.48, 46.31,  4.0, 0.30, 0.00,  0.00,  0.00, 0.00),
    # 00:59.72 - 01:23.62: Huron valleys flooding -> Ongoing adjustment across Great Lakes
    (59.72,  0, -82.52, 44.58,  3.3, 0.34, 0.05,  0.00,  0.05, 0.01),
    (71.38,  0, -84.20, 45.40, 14.2, 0.20, 0.00,  0.00, -0.04, 0.01),
    # 01:23.62 - 01:42.54: Resuming experiment -> Lake Erie empties at -210 ft
    (83.62,  0, -81.10, 42.20,  6.6, 0.18, 0.00,  0.00, -0.04, 0.01),
    (94.86,  0, -79.90, 42.45,  2.8, 0.26, 0.00,  0.00, -0.04, 0.01),
    # 01:42.54 - 01:47.86: Clean seam-free Niagara River
    (102.54, 0, -79.05, 43.08,  2.1, 0.22, 0.00,  0.00, -0.04, 0.01),
    # 01:47.86 - 02:25.98: Dedicated Erie->Niagara->Ontario Elevation Cutaway
    (107.86, 0, -79.50, 43.00,  9.0, 0.00, 0.00,  0.00,  0.00, 0.00),
    # 02:25.98 - 02:50.86: Lake Ontario draining -> Rochester Basin
    (145.98, 0, -77.85, 43.65,  5.0, 0.22, 0.00,  0.00, -0.04, 0.01),
    (163.22, 0, -77.05, 43.52,  2.1, 0.28, 0.00,  0.00, -0.05, 0.01),
    # 02:50.86 - 03:05.38: Dedicated Rochester Basin Sea-Level Cutaway
    (170.86, 0, -77.42, 43.62,  3.3, 0.00, 0.00,  0.00,  0.00, 0.00),
    # 03:05.38 - 03:59.90: Lake Michigan -> East of Milwaukee -> Mid-Lake Plateau -> Chippewa Basin
    (185.38, 0, -86.70, 44.10,  6.5, 0.22, 0.00,  0.00, -0.03, 0.01),
    (194.32, 0, -87.10, 43.25,  2.4, 0.30, 0.00,  0.02, -0.05, 0.01),
    (204.38, 0, -87.02, 43.28,  1.85,0.34, 0.00,  0.00, -0.03, 0.02),
    (219.70, 0, -87.02, 43.28,  2.05,0.32, 0.00,  0.00,  0.04, 0.02),
    (234.26, 0, -86.65, 44.65,  3.1, 0.26, 0.00,  0.00, -0.04, 0.01),
    # 03:59.90 - 04:49.18: Dedicated Differential Glacial Erosion Cutaway
    (239.90, 0, -86.65, 44.65,  3.5, 0.00, 0.00,  0.00,  0.00, 0.00),
    # 04:49.18 - 05:18.86: Four Lakes Disappearing Countdown -> Superior Remains
    (289.18, 0, -85.20, 46.00, 14.0, 0.18, 0.00,  0.00, -0.04, 0.01),
    (292.98, 0, -82.60, 44.70,  5.8, 0.22, 0.00,  0.00, -0.03, 0.01),
    (298.78, 0, -77.90, 43.65,  5.0, 0.22, 0.00,  0.00, -0.03, 0.01),
    (302.62, 0, -86.60, 44.50,  6.6, 0.22, 0.00,  0.00, -0.03, 0.01),
    (308.22, 0, -87.60, 47.50,  9.4, 0.20, 0.00,  0.00, -0.04, 0.01),
    # 05:18.86 - 05:45.94: High-Res NOAA Isle Royale Shaded Relief
    (318.86, 0, -88.90, 48.08,  1.28,0.00, 0.00,  0.03, -0.06, 0.00),
    (331.46, 0, -88.78, 48.12,  0.68,0.00, 0.00,  0.04, -0.05, 0.00),
    (339.00, 0, -88.62, 48.19,  0.72,0.00, 0.00,  0.04, -0.04, 0.00),
    # 05:45.94 - 06:21.66: Dedicated Midcontinent Rift Tectonic Cutaway
    (345.94, 0, -88.00, 47.80,  9.0, 0.00, 0.00,  0.00,  0.00, 0.00),
    # 06:21.66 - 06:35.86: Return to Isle Royale exposed volcanic ridges
    (381.66, 0, -88.80, 48.11,  1.05,0.00, 0.00,  0.03, -0.06, 0.00),
    # 06:35.86 - 06:42.58: Wide Lake Superior revealing scale of depression
    (395.86, 0, -87.80, 47.60,  9.5, 0.22, 0.00,  0.00, -0.04, 0.01),
    # 06:42.58 - 06:58.84: Dedicated Lake Superior 1,332 ft Elevation Cutaway
    (402.58, 0, -86.64, 46.94,  3.1, 0.00, 0.00,  0.00,  0.00, 0.00),
    # 06:58.84 - 07:17.86: Deepest Superior last puddle -> Empty Great Lakes
    (418.84, 0, -86.60, 46.925, 2.2, 0.24, 0.00,  0.00,  0.10, 0.01),
    (433.54, 0, -85.00, 45.00, 18.0, 0.16, 0.00,  0.00, -0.03, 0.00),
    # 07:17.86 - 07:23.62: Dedicated Volume Comparison (Superior vs Other Four Combined)
    (437.86, 0, -85.00, 45.00, 18.0, 0.00, 0.00,  0.00,  0.00, 0.00),
    # 07:23.62 - 07:59.30: Refilling all five basins!
    (443.62, 0, -87.80, 47.60,  9.6, 0.20, 0.00,  0.00,  0.04, 0.01),
    (448.86, 0, -85.00, 45.00, 18.2, 0.16, 0.00,  0.00, -0.03, 0.00),
    (455.86, 0, -88.88, 48.11,  1.25,0.00, 0.00,  0.02,  0.03, 0.00),
    (459.62, 0, -87.02, 43.28,  2.1, 0.30, 0.00,  0.00,  0.04, 0.01),
    (462.50, 0, -82.52, 44.58,  2.9, 0.32, 0.00,  0.00,  0.04, 0.01),
    (465.49, 0, -82.40, 41.90,  3.8, 0.24, 0.00,  0.03,  0.05, 0.01),
    (472.94, 1,   5.00,  0.00, 46.0, 0.92, 0.00, -0.04, -0.04, 0.02),
    # 07:59.30 - 08:16.02: Travel inland -> Ridge Avenue through Chicago/Evanston
    (479.30, 1,  -4.00, -1.00, 32.0, 0.88, 0.04, -0.03, -0.08, 0.02),
    # 08:16.02 - 08:35.98: Dedicated Glacial Lake Chicago Highstand Cutaway
    (496.02, 1,  -5.00, -8.00, 32.0, 0.00, 0.00,  0.00,  0.00, 0.00),
    # 08:35.98 - 08:56.82: Modern Ridge Avenue street grid & ancient shoreline finale
    (515.98, 1,  -5.50,-14.00, 26.0, 0.86, 0.02,  0.00,  0.22, 0.02),
]

def _render_isle_relief(im, t, w, h, x, y, L):
    """High-resolution NOAA Isle Royale shaded relief harmonized to V4 colors."""
    M = np.float32([
        [1200.0 * L / w, 0.0, 1200.0 * (x + 90.0 - L * 0.5)],
        [0.0, 1200.0 * L / (w * 1.4), 1200.0 * (48.5 + y / 1.4 - L * h / w / 2.8)]
    ])
    def sample(z):
        return c.warpAffine(z, M, (w, h), flags=c.INTER_LINEAR | c.WARP_INVERSE_MAP, borderMode=c.BORDER_REPLICATE)
    d = sample(I)
    light = sample(relief + grid)
    if t >= 455.86:
        # Water refilling smoothly around the ridges (455.86 -> 459.62)
        d = d + 85.0 * (1.0 - ss(t, 455.90, 459.50))
    # Harmonized V4 satellite land green-olive & deep Lake Superior blue
    for j, (land_c, water_c) in enumerate([(76, 12), (108, 80), (66, 122)]):
        im[:, :, j] = np.clip(
            np.where(d > 0, land_c + light + d * 0.16, water_c + light * 0.24 + d * 0.25 + 4 * sin(t)),
            4, 250
        ).astype(np.uint8)

def frame(t, w):
    """Deterministic global-timeline renderer for BEDROCK EP001 PART 2 V4."""
    h = w * 9 // 16

    # =========================================================================
    # DEDICATED FULL-SCREEN V4 SCIENTIFIC & GEOLOGICAL CUTAWAYS
    # =========================================================================
    # SEQ 01 (00:00.00 - 00:12.78): Bit-exact continuation from Part 1 V4 final frame!
    if t < 12.78:
        return v4_p2.opening_north_bay_scene(t, w, h)
    # SEQ 04 (00:42.50 - 00:59.72): Post-glacial rebound lifting North Bay outlet
    if 42.50 <= t < 59.72:
        return v4_p2.rebound_outlet_scene(t, w, h)
    # SEQ 08 (01:47.86 - 02:25.98): Erie -> Niagara -> Ontario true-scale elevation profile
    if 107.86 <= t < 145.98:
        return v4_p2.erie_ontario_profile_scene(t, w, h)
    # SEQ 10B (02:50.86 - 03:05.38): Rochester Basin 560 ft below sea level & Atlantic flood
    if 170.86 <= t < 185.38:
        return v4_p2.rochester_sea_level_scene(t, w, h)
    # SEQ 13 (03:59.90 - 04:49.18): Differential glacial erosion cutaway
    if 239.90 <= t < 289.18:
        return v4_p2.glacial_erosion_scene(t, w, h)
    # SEQ 16A (05:45.94 - 06:21.66): Midcontinent Rift >1 billion years ago
    if 345.94 <= t < 381.66:
        return v4_p2.midcontinent_rift_scene(t, w, h)
    # SEQ 17B (06:42.58 - 06:58.84): Lake Superior 1,332 ft depth & sea level cutaway
    if 402.58 <= t < 418.84:
        return v4_p2.superior_sea_level_scene(t, w, h)
    # SEQ 18 (07:17.86 - 07:23.62): Volume Comparison — Superior vs Other Four Combined
    if 437.86 <= t < 443.62:
        return v4_p2.superior_volume_scene(t, w, h)
    # SEQ 20B (08:16.02 - 08:35.98): Glacial Lake Chicago highstand & sand/gravel beach ridge
    if 496.02 <= t < 515.98:
        return v4_p2.glacial_lake_chicago_scene(t, w, h)

    # =========================================================================
    # MAP & 3D ENVIRONMENTAL SEQUENCES
    # =========================================================================
    im = np.empty((h, w, 3), np.uint8)
    k = max(i for i, v in enumerate(shots) if t >= v[0])
    start, m, x, y, L, p, A, pan_x, zoom_d, rot_d = shots[k]
    t_end = (shots + [(536.84,)])[k + 1][0]
    u = max(0.0, min(1.0, (t - start) / max(1e-4, t_end - start)))

    su = u * u * (3.0 - 2.0 * u)
    L = L * (1.0 + zoom_d * su)
    A = A + (u - 0.5) * rot_d
    x = x + (u - 0.5) * L * pan_x
    if m == 0:
        y *= -1.4
    elif t >= 479.30:
        # Gentle northward glide along Ridge Avenue
        y = y - 0.65 * (t - start)

    # Word-synced global water-level drawdown / refill timeline (in feet)
    if t < 19.58:
        drop = 120.0
    elif t < 28.70:
        drop = 120.0 + 180.0 * ss(t, 20.50, 25.50)          # falls hundreds of feet (to 300 ft)
    elif t < 59.72:
        drop = 300.0                                         # Lake Chippewa & Lake Stanley
    elif t < 71.38:
        drop = 300.0 * (1.0 - ss(t, 60.40, 71.00))          # basins refill & route submerges
    elif t < 83.62:
        drop = 0.0                                           # modern Great Lakes still adjusting
    elif t < 94.86:
        drop = 120.0 + 90.0 * ss(t, 84.50, 91.40)           # resume experiment -> 210 ft!
    elif t < 102.54:
        drop = 210.0                                         # Lake Erie empty
    elif t < 107.86:
        drop = 0.0                                           # Niagara River normally carries water
    elif t < 163.22:
        drop = 210.0 + 470.0 * ss(t, 154.60, 163.00)        # Ontario retreating into separate pools
    elif t < 170.86:
        drop = 680.0 + 60.0 * ss(t, 163.50, 169.50)         # Rochester Basin
    elif t < 194.32:
        drop = 620.0 + 160.0 * ss(t, 187.50, 193.80)        # Lake Michigan below sea level
    elif t < 204.38:
        drop = 260.0 * ss(t, 196.20, 204.00)                # Mid-Lake Plateau emerging east of Milwaukee
    elif t < 219.70:
        drop = 260.0 + 50.0 * ss(t, 205.00, 218.50)         # Deep channels around plateau
    elif t < 234.26:
        drop = 310.0 * (1.0 - ss(t, 226.20, 233.20))        # Former island -> back to modern surface
    elif t < 239.90:
        drop = 450.0 * ss(t, 234.30, 237.50)                # Chippewa Basin
    elif t < 292.98:
        drop = 540.0 + 210.0 * ss(t, 289.20, 292.90)        # Drop toward 750 ft
    elif t < 298.78:
        drop = 750.0                                         # Huron disappears at 750 ft
    elif t < 302.62:
        drop = 750.0 + 52.0 * ss(t, 298.90, 301.20)         # Ontario bottom at 802 ft
    elif t < 308.22:
        drop = 802.0 + 123.0 * ss(t, 302.80, 306.80)        # Michigan bottom at 925 ft
    elif t < 318.86:
        drop = 925.0                                         # Superior still >400 ft deep!
    elif t < 402.58:
        drop = 925.0 + 295.0 * ss(t, 396.00, 402.40)        # Superior scale
    elif t < 433.54:
        drop = 1220.0 + 112.0 * ss(t, 418.90, 424.20)       # Final puddle disappears at 1,332 ft
    elif t < 443.62:
        drop = 1332.0                                        # All five empty
    elif t < 448.86:
        drop = 1332.0 - 432.0 * ss(t, 444.20, 448.80)       # Refill: Superior deepest valleys
    elif t < 455.86:
        drop = 900.0 - 540.0 * ss(t, 448.90, 455.80)        # Pools expanding & spilling across gaps
    elif t < 459.62:
        drop = 300.0                                         # Isle Royale refill
    elif t < 462.50:
        drop = 300.0 - 120.0 * ss(t, 459.70, 462.40)        # Plateau off Milwaukee submerging
    elif t < 465.49:
        drop = 180.0 - 90.0 * ss(t, 462.60, 465.40)         # Huron hunting grounds submerging
    elif t < 472.94:
        drop = 90.0 * (1.0 - ss(t, 465.60, 472.40))         # Erie flooding western basin
    elif t < 479.30:
        drop = 28.0 * (1.0 - ss(t, 473.00, 476.50))         # Water returns to Chicago
    else:
        drop = 0.0

    level = drop * 0.3048
    isle_mode = (318.86 <= t < 345.94) or (381.66 <= t < 395.86) or (455.86 <= t < 459.62)

    if isle_mode:
        _render_isle_relief(im, t, w, h, x, y, L)
    else:
        lib.paint(
            ct.c_void_p(im.ctypes.data),
            ct.c_void_p(D.ctypes.data),
            w, h, m,
            *map(ct.c_float, [t, x, y, L, p, A, level])
        )

    def pt(a, b, z=0):
        a, b = a - x, b - y
        U = a * cos(A) + b * sin(A)
        V = b * cos(A) - a * sin(A)
        q = max(.22, L * (1 + p * .45) - V * p)
        return round(w * (.5 + U * (1 + p * .45) / q)), round(h / 2 + w * (V - z * (.24 + p * .68)) / q)

    # Determine when bottom-left amber depth counter should be displayed
    counter_active = (
        (19.58 <= t < 28.70) or
        (83.62 <= t < 102.54) or
        (145.98 <= t < 170.86) or
        (194.32 <= t < 239.90) or
        (289.18 <= t < 318.86) or
        (395.86 <= t < 402.58) or
        (418.84 <= t < 437.86) or
        (443.62 <= t < 455.86) or
        (459.62 <= t < 472.94)
    )

    if m == 0 and not isle_mode:
        v4_p2.countries(im, t, w, x, y, L, p, A, level, D, pt)
        v4_p2.highlights(im, t, w, x, y, L, p, A, D)

    from layer import compose
    im = compose(im, t, w, h, lib, pt, x, y, L, A, p, drop, start, D, counter_active=counter_active)

    if m == 0 and not isle_mode:
        im = np.array(im)
        v4_p2.ridge(im, t, pt, D)
        v4_p2.names(im, t, w, pt, counter_active=counter_active)

    return im

if __name__ == '__main__':
    for s in sys.argv[1:]:
        c.imwrite('/tmp/p2v4_f' + s + '.jpg', frame(float(s), 1280)[:, :, ::-1])
