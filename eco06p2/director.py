import ctypes as ct, numpy as np, sys, math, bisect, json
from math import sin, cos, pi, sqrt
try:
 import cairo as C
except ImportError:
 import cairocffi as C

D = json.load(open('cues.json'))
CAP = D['captions']
START = [a for a, b, w in CAP]

L = ct.CDLL('./raster.so')
F = ct.c_float; I = ct.c_int; U = ct.c_uint
def bind(n, args, rest=None):
 f = getattr(L, n); f.argtypes = args; f.restype = rest; return f

begin = bind('begin', [ct.c_void_p, I, I] + [F]*7 + [I])
finish = bind('finish', [])
box0 = bind('box', [F]*8 + [U])
bev0 = bind('bevel', [F]*9 + [U])
cyl0 = bind('cylinder', [F]*6 + [I, U])
ell0 = bind('ellipsoid', [F]*6 + [U])
tri0 = bind('triangle', [F]*9 + [U])
proj = bind('project', [F]*3 + [ct.POINTER(F)])
tex0 = bind('screen_texture', [I, I, ct.c_void_p, I], I)
quad0 = bind('screen_quad', [I] + [F]*12)

N = 0x162d41; B = 0x285d9c; G = 0x267765; R = 0xc24d3b
W = 0xf8f3e8; W2 = 0xf0e7d6; GRID = 0xe3d8c3; INK = 0x3b4d5c; Y = 0xe5a93c; WOOD = 0xb57f50
DUR = 426
P1_END_T = 13499.0 / 30.0

def color(k): return tuple(((k >> i) & 255) / 255.0 for i in (16, 8, 0))
def darken(k, f=0.84):
 r, g, b = (k >> 16) & 255, (k >> 8) & 255, k & 255
 return (int(r * f) << 16) | (int(g * f) << 8) | int(b * f)
def cl(x): return max(0.0, min(1.0, x))
def smooth(x): x = cl(x); return x * x * (3.0 - 2.0 * x)
def ease_out(x): x = cl(x); return 1.0 - (1.0 - x) ** 3
def q(a, b): return smooth((t - a) / max(1e-6, b - a))
def qo(a, b): return ease_out((t - a) / max(1e-6, b - a))
def lerp(a, b, u): return a + (b - a) * u
def mix(a, b, u): return tuple(lerp(x, y, u) for x, y in zip(a, b))
def add(a, b): return tuple(x + y for x, y in zip(a, b))
def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def scale3(v, s): return (v[0]*s, v[1]*s, v[2]*s)
def dot3(a, b): return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]
def norm3(v): return sqrt(dot3(v, v) + 1e-12)
def unit3(v): n = norm3(v); return (v[0]/n, v[1]/n, v[2]/n)

def face_toward(src_xy, dst_xy):
 dx = dst_xy[0] - src_xy[0]
 dy = dst_xy[1] - src_xy[1]
 return math.atan2(dx, -dy)

def make_surface(arr, w, h):
 raw = arr.view(np.uint8)
 if hasattr(C.ImageSurface, 'create_for_data'):
  return C.ImageSurface.create_for_data(raw, C.FORMAT_RGB24, w, h, w * 4)
 return C.ImageSurface(C.FORMAT_RGB24, w, h, data=raw, stride=w * 4)

def box(x, y, z, a, b, c0, k=N, yaw=0, pitch=0): box0(x, y, z, a, b, c0, yaw, pitch, k)
def bevel(x, y, z, a, b, d, k=N, yaw=0, pitch=0, r=.035): bev0(x, y, z, a, b, d, yaw, pitch, r, k)
def ell(x, y, z, a, b, c0, k): ell0(x, y, z, a, b, c0, k)
def cyl(x, y, z, a, b, h, k, axis=0): cyl0(x, y, z, a, b, h, axis, k)
def triangle(a, b, c0, k): tri0(*a, *b, *c0, k)

def cam(p, target, w, indoor=False):
 begin(buf.ctypes.data, WIDTH, HEIGHT, *p, *target, w, int(indoor))

def transform(o, yaw, p):
 x, y, z = p
 return (o[0] + x*cos(yaw) - y*sin(yaw), o[1] + x*sin(yaw) + y*cos(yaw), o[2] + z)

def pb(o, yaw, p, d, k, r=.024, pitch=0):
 bevel(*transform(o, yaw, p), *d, k, yaw, pitch, r)

def limb(a, b, w, d, k, r=.020):
 v = sub(b, a); h = sqrt(sum(x*x for x in v))
 if h < .001: return
 yaw = math.atan2(v[0], -v[1]); pitch = math.atan2(sqrt(v[0]*v[0] + v[1]*v[1]), v[2])
 bevel(*mix(a, b, .5), w, d, h + .020, k, yaw, pitch, r)

def solve_ik_2bone(root, target, l1, l2, pole_hint):
 v = sub(target, root)
 d = norm3(v)
 max_d = (l1 + l2) * 0.982
 min_d = abs(l1 - l2) + 0.04
 d_clamped = max(min_d, min(max_d, d))
 dir_v = unit3(v) if d > 1e-5 else (0.0, -1.0, 0.0)
 eff = add(root, scale3(dir_v, d_clamped))
 cos_a = max(-1.0, min(1.0, (l1*l1 + d_clamped*d_clamped - l2*l2) / (2.0 * l1 * d_clamped)))
 along = l1 * cos_a
 perp_len = sqrt(max(0.0, l1*l1 - along*along))
 proj_p = dot3(pole_hint, dir_v)
 perp = sub(pole_hint, scale3(dir_v, proj_p))
 if norm3(perp) < 1e-4:
  perp = (0.0, 0.0, -1.0)
 perp = unit3(perp)
 elbow = add(add(root, scale3(dir_v, along)), scale3(perp, perp_len))
 return elbow, eff

def rect(x, y, w, h, k, alpha=1.0):
 c.set_source_rgba(*color(k), alpha); c.rectangle(x, y, w, h); c.fill()

def rrect(x, y, w, h, r, k, alpha=1.0, stroke=None, lw=2):
 if w <= 0.5 or h <= 0.5: return
 r = min(r, w/2, h/2)
 c.new_path()
 c.arc(x+w-r, y+r, r, -pi/2, 0); c.arc(x+w-r, y+h-r, r, 0, pi/2)
 c.arc(x+r, y+h-r, r, pi/2, pi); c.arc(x+r, y+r, r, pi, 3*pi/2)
 c.close_path()
 if k is not None:
  c.set_source_rgba(*color(k), alpha)
  if stroke is not None: c.fill_preserve()
  else: c.fill()
 if stroke is not None:
  c.set_source_rgba(*color(stroke), 1.0); c.set_line_width(lw); c.stroke()

def line(x1, y1, x2, y2, k, lw=2.5, alpha=1.0):
 c.set_source_rgba(*color(k), alpha); c.set_line_width(lw)
 c.move_to(x1, y1); c.line_to(x2, y2); c.stroke()

def dashed_line(x1, y1, x2, y2, k, lw=2.5, dash=(8, 6), alpha=0.85):
 c.save(); c.set_source_rgba(*color(k), alpha); c.set_line_width(lw)
 c.set_dash(list(dash)); c.move_to(x1, y1); c.line_to(x2, y2); c.stroke(); c.restore()

def text(v, x, y, size, k=N, w=1100, align='center'):
 c.set_font_size(size); v = str(v)
 xb, yb, tw, th, _, _ = c.text_extents(v)
 if tw > w and tw > 1:
  c.set_font_size(size * w / tw)
  xb, yb, tw, th, _, _ = c.text_extents(v)
 c.set_source_rgb(*color(k))
 ox = tw/2 if align == 'center' else (tw if align == 'right' else 0)
 c.move_to(x - ox - xb, y - th/2 - yb)
 c.show_text(v); c.new_path()

def pill(v, x, y, k=N, tc=W, size=20, pad_x=22, h=40):
 c.set_font_size(size); _, _, tw, _, _, _ = c.text_extents(str(v))
 pw = min(1160, tw + pad_x*2)
 rrect(x - pw/2, y - h/2, pw, h, h/2, k); text(v, x, y, size, tc, pw - 16)

def cream_stage():
 rect(0, 0, 1280, 720, W, 1.0)
 c.set_source_rgba(*color(GRID), 0.72); c.set_line_width(1.3)
 hy = 435
 for i in range(1, 10):
  yy = hy + (i/9.0)**1.65 * 285; c.move_to(0, yy); c.line_to(1280, yy); c.stroke()
 for i in range(-12, 13):
  c.move_to(640 + i*62, hy); c.line_to(640 + i*185, 720); c.stroke()
 c.set_source_rgba(*color(GRID), 0.25); c.set_line_width(1.0)
 for gx in range(80, 1280, 80): c.move_to(gx, 0); c.line_to(gx, hy); c.stroke()
 for gy in range(80, hy, 80): c.move_to(0, gy); c.line_to(1280, gy); c.stroke()

# Dedicated Part 2 character roster (Maya matches Part 1 role 0 identically!)
# (hair, skin, top, bottom, shoe, fem, glasses, jacket_col, mustache, cap_col)
CAST = [
 (0x4f2c1b, 0xf4c599, 0xd94b34, 0x2c435c, 0x332c28, True,  False, None,     False, None),     # 0: Maya (protagonist)
 (0x2a2320, 0xd9a176, 0x244261, 0x244261, 0x201e1c, False, False, None,     True,  0x1a324a), # 1: Auto mechanic (coveralls + cap)
 (0x3b261c, 0xc28a62, 0x3c7558, 0x303842, 0x262422, False, False, None,     False, None),     # 2: Grocery aisle shopper
 (0x6e4a2e, 0xf2c8a2, 0xc77d38, 0x2d3a4b, 0x2a2624, True,  False, None,     False, None),     # 3: Grocery aisle shopper 2
]

def actor(x, y, role=0, yaw=0, seat=False, activity='idle', moment=0, hand_target=None, expr='neutral', left_target=None, bend=0.0, seat_z=0.48):
 hair, skin, shirt, pants, shoe_col, fem, glasses, jcol, stache, cap_col = CAST[role % len(CAST)]
 o = (x, y, 0)
 tr = lambda p: transform(o, yaw, p)
 base = (seat_z + 0.10 if seat else .86) - bend * 0.56
 breathe = .006 * sin(t * 2.0 + role)
 tw = .38 if fem else .45
 td = .24 if fem else .27
 th = .43 if fem else .46
 torso_pitch = (-.03 if seat else 0.0) - bend * 0.52
 shz = base + th * cos(torso_pitch) + breathe
 shy = th * sin(torso_pitch) * 0.72
 zhead = shz + .315

 pb(o, yaw, (0, 0, base - .02), (tw * .96, td * .96, .16), pants, .028)
 pb(o, yaw, (0, shy * 0.5, base + th * .50), (tw, td, th), shirt, .036, torso_pitch)
 if jcol is not None:
  for sgn in [-1, 1]:
   pb(o, yaw, (sgn * tw * .31, shy * 0.5 - .01, base + th * .50), (tw * .40, td + .018, th + .01), jcol, .030, torso_pitch)
  pb(o, yaw, (0, shy * 0.5 - td/2 - .010, base + th * .54), (.052, .014, .25), R, .005, torso_pitch)
 elif fem:
  pb(o, yaw, (0, shy * 0.5 - td/2 - .002, shz - .045), (.14, .014, .065), skin, .008)

 pb(o, yaw, (0, shy, shz + .055), (.14, .14, .13), skin, .020)

 head_y = shy + (-.028 if activity == 'phone' else -.008)
 head = (0, head_y, zhead)
 head_ang = (.14 + .018 * sin(t * 1.1)) if activity == 'phone' else (.018 * sin(t * .8 + role) - bend * 0.12)
 def htr(p):
  px, py, pz = p; dy = py - head_y; dz = pz - zhead
  return (px, head_y + dy*cos(head_ang) - dz*sin(head_ang), zhead + dy*sin(head_ang) + dz*cos(head_ang))
 def hb(p, d, k, r=.022, pitch=0):
  pb(o, yaw, htr(p), d, k, r, pitch + head_ang)

 hb(head, (.43, .38, .43), skin, .030)
 for sgn in [-1, 1]:
  hb((sgn * .22, head_y + .01, zhead - .02), (.050, .075, .11), skin, .016)

 if fem:
  hb((0, head_y + .02, zhead + .205), (.47, .43, .105), hair, .024)
  hb((0, head_y + .205, zhead - .025), (.47, .090, .45), hair, .022)
  for sgn in [-1, 1]:
   hb((sgn * .232, head_y + .045, zhead - .045), (.060, .23, .42), hair, .018)
   hb((sgn * .115, head_y - .178, zhead + .162), (.18, .060, .080), hair, .016)
  hb((-.04, head_y - .182, zhead + .176), (.15, .055, .060), hair, .015)
 else:
  hb((0, head_y + .015, zhead + .215), (.46, .42, .11), hair, .024)
  hb((0, head_y + .188, zhead + .055), (.45, .082, .26), hair, .020)
  hb((-.075, head_y - .145, zhead + .232), (.26, .15, .075), hair, .020)
  for sgn in [-1, 1]:
   hb((sgn * .222, head_y + .055, zhead + .095), (.042, .21, .15), hair, .013)

 if cap_col is not None:
  hb((0, head_y + .01, zhead + .235), (.47, .43, .10), cap_col, .022)
  hb((0, head_y - .22, zhead + .195), (.40, .18, .035), cap_col, .010)

 blink = (t + 2.3 + role * .77) % 5.1
 closed = blink < .09
 lid_col = darken(skin, 0.86)
 for sgn in [-1, 1]:
  ex = sgn * .098
  if closed:
   hb((ex, head_y - .195, zhead + .022), (.058, .015, .078), lid_col, .006)
   hb((ex, head_y - .198, zhead - .014), (.058, .012, .010), 0x2b2420, .003)
  else:
   hb((ex, head_y - .195, zhead + .018), (.050, .015, .088), 0x1c2026, .007)
   hb((ex - .011, head_y - .203, zhead + .042), (.016, .008, .018), 0xffffff, .003)

  bz = zhead + .090
  if expr in ('hesitant', 'worried'):
   b_in = (ex - sgn * .042, head_y - .202, bz + .018)
   b_out = (ex + sgn * .046, head_y - .202, bz - .008)
  elif expr == 'pleased':
   b_in = (ex - sgn * .042, head_y - .202, bz + .010)
   b_out = (ex + sgn * .046, head_y - .202, bz + .004)
  else:
   b_in = (ex - sgn * .042, head_y - .202, bz + .002)
   b_out = (ex + sgn * .046, head_y - .202, bz + .002)
  limb(tr(htr(b_in)), tr(htr(b_out)), .020, .018, hair, .005)

 hb((0, head_y - .198, zhead - .028), (.042, .030, .045), skin, .011)
 if stache:
  hb((0, head_y - .202, zhead - .068), (.155, .022, .036), hair, .007)

 mz = zhead - .102
 if expr in ('hesitant', 'worried'):
  hb((0, head_y - .196, mz), (.078, .016, .036), 0x5c231c, .009)
 elif expr == 'pleased':
  hb((0, head_y - .196, mz), (.108, .015, .026), 0x5c2920, .007)
  hb((0, head_y - .200, mz + .004), (.078, .010, .011), 0xf8f4ec, .004)
 elif expr == 'talking':
  mh = .022 + .026 * abs(sin(t * 10.5 + role))
  hb((0, head_y - .196, mz), (.084, .016, mh), 0x541f1a, .007)
 else:
  hb((0, head_y - .196, mz), (.084, .015, .018), 0x7a4236, .005)

 phase = moment * 2 * pi
 lw_leg = .144 if fem else .162
 l_thigh = .39; l_shin = .38
 for sgn in [-1, 1]:
  lx = sgn * (.095 if fem else .108)
  hip = (lx, 0, base - .02)
  if seat:
   foot = (lx, -.40, .10)
   knee, foot = solve_ik_2bone(hip, foot, l_thigh, l_shin, (0, -1.0, 0.35))
  else:
   dy = -.18 * sin(phase + sgn * pi/2) if activity == 'walk' else 0
   lift = .068 * max(0, cos(phase + sgn * pi/2)) if activity == 'walk' else 0
   foot = (lx, dy, .10 + lift)
   knee, foot = solve_ik_2bone(hip, foot, l_thigh, l_shin, (0, -1.0, 0.15))
  limb(tr(hip), tr(knee), lw_leg, lw_leg + .008, pants, .020)
  pb(o, yaw, knee, (lw_leg * .95, lw_leg * .95, lw_leg * .95), pants, .026)
  limb(tr(knee), tr(foot), lw_leg - .008, lw_leg, pants, .018)
  pb(o, yaw, (foot[0], foot[1] - .055, foot[2] - .038), (.16, .27, .12), shoe_col, .024)
  pb(o, yaw, (foot[0], foot[1] - .055, foot[2] - .088), (.17, .28, .030), 0xe6e2d8, .009)

 sleeve_col = jcol if jcol else shirt
 arm_w = .118 if fem else .132
 l_upper = .245 if fem else .265
 l_fore  = .235 if fem else .255
 for sgn in [-1, 1]:
  shoulder = (sgn * (tw/2 + .052), shy * 0.6, shz - .065)
  pole = (sgn * 0.55, 0.35, -0.55)
  if activity == 'phone':
   if sgn < 0:
    tgt = (-.092, -.405, base + .485)
   else:
    sway = .006 * sin(t * 2.0)
    tgt = (.096, -.405, base + .480 + sway)
   pole = (sgn * 0.55, 0.30, -0.80)
  elif hand_target and sgn > 0:
   tgt = hand_target; pole = (0.75, 0.20, -0.55)
  elif left_target and sgn < 0:
   tgt = left_target; pole = (-0.75, 0.20, -0.55)
  else:
   dy = .16 * sin(phase + sgn * pi/2) if activity == 'walk' else -.025 * max(0, sin(t * 1.4 + role))
   tgt = (sgn * (tw/2 + .062), shy + dy, shz - .065 - (l_upper + l_fore) * 0.92)
   pole = (sgn * 0.25, 0.45, -0.25)

  elbow, end = solve_ik_2bone(shoulder, tgt, l_upper, l_fore, pole)
  pb(o, yaw, shoulder, (arm_w * 1.02, arm_w * 1.02, arm_w * 1.02), sleeve_col, .026)
  limb(tr(shoulder), tr(elbow), arm_w, arm_w + .006, sleeve_col, .018)
  pb(o, yaw, elbow, (arm_w * .88, arm_w * .88, arm_w * .88), sleeve_col if jcol else skin, .022)
  limb(tr(elbow), tr(end), arm_w * .84, arm_w * .86, jcol if jcol else skin, .016)
  pb(o, yaw, end, (.092, .088, .094), skin, .020)
  if sgn < 0: hand_L_w = tr(end)
  else: hand_R_w = tr(end)
 return hand_L_w, hand_R_w

# =====================================================================
# 3D PROPS & SETS (100% GROUNDED, ZERO CLIPPING)
# =====================================================================
def floor(w=10, d=8, k=0xcfa982):
 box(0, 0, -.10, w, d, .20, k)
 for i in range(-int(w/2), int(w/2) + 1):
  box(i, 0, .001, .016, d, .003, 0xb8936e if k == 0xd4ae86 else darken(k, 0.89))

def window(x, y, z, w, h, sky=0x7ec2eb):
 box(x, y, z, w, .06, h, sky)
 for a in [-1, 0, 1]: box(x + a*w/2, y - .042, z, .05, .08, h + .08, 0xfaf7f0)
 for a in [-1, 0, 1]: box(x, y - .042, z + a*h/2, w + .05, .08, .05, 0xfaf7f0)

def plant(x, y):
 cyl(x, y, .16, .20, .20, .32, 0xb36f49)
 for i in range(7):
  a = i * 2.4; ell(x + .17*cos(a), y + .17*sin(a), .45 + .05*(i%3), .13, .16, .29, 0x3f8048 if i%2 else 0x5ca354)

def couch(x, y, k=0x3a7c78, cush=0x5ca19a, pillow=0xebba5b, yaw=0):
 o = (x, y, 0)
 pb(o, yaw, (0, 0, .28), (2.75, .94, .42), k, .075)
 pb(o, yaw, (0, .39, .78), (2.75, .24, .88), k, .075)
 for sgn in [-1, 1]:
  pb(o, yaw, (sgn*1.28, 0, .59), (.25, .95, .46), k, .065)
  pb(o, yaw, (sgn*.59, -.06, .48), (1.14, .74, .16), cush, .06)
  pb(o, yaw, (sgn*.94, .24, .91), (.39, .18, .39), pillow, .042, .15)
 for a in [-1, 1]:
  for b in [-1, 1]: pb(o, yaw, (a*1.16, b*.32, .075), (.10, .10, .15), 0x5c4230, .01)

def counter(x, y, z=.90, w=2.5, d=.78, k=WOOD):
 bevel(x, y, z, w, d, .10, k, r=.018)
 for i in [-1, 1]:
  for j in [-1, 1]: box(x + i*(w/2 - .12), y + j*(d/2 - .10), z/2, .09, .09, z, 0x614e3d)

def carton(x, y, z, w=.40, d=.33, h=.22, k=0xc28f57):
 bevel(x, y, z + h/2, w, d, h, k, r=.012)
 box(x, y, z + h + .003, .065, d, .007, 0xe0ca9f)
 box(x + w*.23, y - d/2 - .002, z + h*.6, w*.27, .005, h*.35, 0xf6f3ea)

def tree(x, y, s=1):
 cyl(x, y, .95*s, .16*s, .16*s, 1.9*s, 0x825a3c)
 for a, b, z, rx, k in [(0,0,2.2,1.15,0x357d3e),(-.5,.1,2.3,.78,0x4fa148),(.47,.12,2.55,.8,0x448f42),(0,-.26,2.93,.82,0x6eb854)]:
  ell(x + a*s, y + b*s, z*s, rx*s, rx*s, .92*rx*s, k)

def sedan(x, y, z=0.0, col=0x335d85, worn_fl=False, facing=1, driver=False):
 # Realistic procedural 3D sedan sitting flush on z=0.0; facing=+1 -> headlights at +x (driving left-to-right)!
 s = 1.0 if facing >= 0 else -1.0
 # Main lower body + bumpers
 bevel(x, y, z + .62, 3.85, 1.72, .56, col, r=.08)
 box(x + s*1.94, y, z + .44, .12, 1.66, .18, 0x2a3138)
 box(x - s*1.94, y, z + .44, .12, 1.66, .18, 0x2a3138)
 # Cabin shifted slightly rearward (-0.18*s) so hood is longer in front (+s)!
 cab_x = x - s*.18
 bevel(cab_x, y, z + 1.12, 2.02, 1.48, .50, col, r=.07)
 # Cleanly offset glass panels (zero z-fighting with cabin body!)
 box(cab_x + s*1.03, y, z + 1.10, .04, 1.28, .38, 0x9ec9e0)
 box(cab_x - s*1.03, y, z + 1.10, .04, 1.28, .36, 0x8bb6cc)
 for sgn in [-1, 1]:
  box(cab_x, y + sgn*.76, z + 1.10, 1.56, .035, .35, 0x9ec9e0)
  # Side door pillars & mirrors
  box(cab_x + s*.06, y + sgn*.78, z + 1.10, .10, .03, .38, col)
  box(cab_x + s*.72, y + sgn*.90, z + .96, .14, .16, .10, col)
 # Visible Maya driver silhouette behind the window when driving!
 if driver:
  box(cab_x + s*.22, y - s*.28, z + 1.00, .28, .28, .26, 0xd94b34)
  box(cab_x + s*.22, y - s*.28, z + 1.22, .24, .24, .22, 0xf4c599)
  box(cab_x + s*.18, y - s*.28, z + 1.28, .27, .27, .12, 0x4f2c1b)
 # Front headlights + grille at +s*1.94; red taillights at -s*1.94
 for sgn in [-1, 1]:
  box(x + s*1.94, y + sgn*.56, z + .66, .06, .34, .16, 0xfff0a8)
  box(x - s*1.94, y + sgn*.58, z + .68, .06, .32, .14, R)
 box(x + s*1.95, y, z + .56, .05, .74, .18, 0x22282e)
 # 4 grounded tires (radius 0.34m, center z=0.34m -> flush on asphalt/bay floor!)
 for wx, wy in [(s*1.18, -.82), (-s*1.18, -.82), (s*1.18, .82), (-s*1.18, .82)]:
  cyl(x + wx, y + wy, z + .34, .34, .34, .24, 0x22262b, 1)
  cyl(x + wx, y + wy, z + .34, .18, .18, .26, 0xc2c9d0, 1)
  if worn_fl and (wx * s > 0) and wy < 0:
   # Distinct worn/bald inner tread band on front-left tire facing camera!
   cyl(x + wx, y + wy + .06, z + .34, .348, .348, .09, 0x998470, 1)

def apt():
 floor(9, 7, 0xd4ae86)
 box(0, 3.42, 1.55, 9, .15, 3.1, 0xf2e6d3)
 box(-4.45, 0, 1.55, .12, 7, 3.1, 0xebd9c0)
 window(-2.45, 3.31, 1.90, 2.40, 1.55)
 window(2.50, 3.31, 1.90, 2.40, 1.55)
 bevel(0, 3.33, 2.15, 1.55, .05, .95, 0x6b4c35, r=.015)
 box(0, 3.30, 2.15, 1.38, .02, .78, 0x8cc4e8)
 box(0, 3.29, 1.92, 1.38, .02, .30, 0x5d9c58)
 for i in [-1, 1]: box(i*3.7, 3.12, 1.85, .48, .14, 2.20, 0xb88f6c)
 bevel(0, -.55, .018, 3.4, 2.6, .035, 0xd8c3a5, r=.012)
 couch(0, .10)
 counter(-.03, -1.42, .43, 1.45, .66, 0xb87e4b)
 cyl(.42, -1.43, .52, .075, .075, .15, 0xf2ead9)
 box(-.44, -1.4, .503, .34, .24, .04, 0x355c7d)
 plant(2.65, 1.1)
 bevel(-2.8, 1.6, .53, 1.1, .55, 1.06, 0xa17650, r=.02)
 for i in range(4): box(-3.15 + i*.14, 1.6, 1.20, .09, .27, .28, [N, B, G, R][i])
 cyl(2.2, .7, .72, .035, .035, 1.44, 0x8a6c50)
 cyl(2.2, .7, .04, .20, .20, .08, 0x8a6c50)
 cyl(2.2, .7, 1.43, .24, .24, .26, 0xf7d89c)

screen_id = -1
PHONE = (.002, -.415, 1.135)

def sign3d(x, y, z, w, h, title, subtext='', bg=W, tc=N, sc=G, yaw=0):
 global c, screen_id
 old = globals().get('c')
 a = np.empty((176, 256), np.uint32); su = make_surface(a, 256, 176)
 c = C.Context(su); c.select_font_face('DejaVu Sans', 0, 1)
 rect(0, 0, 256, 176, bg)
 rrect(6, 6, 244, 164, 10, None, 1.0, tc, 4)
 if subtext:
  text(title, 128, 62, 42, tc, 224)
  text(subtext, 128, 124, 30, sc, 224)
 else:
  text(title, 128, 88, 44, tc, 224)
 su.flush(); screen_id = tex0(256, 176, a.ctypes.data, screen_id); c = old
 o = (x, y, z)
 pts = [transform(o, yaw, (-w/2, 0, h/2)), transform(o, yaw, (w/2, 0, h/2)),
        transform(o, yaw, (w/2, 0, -h/2)), transform(o, yaw, (-w/2, 0, -h/2))]
 quad0(screen_id, *[val for v in pts for val in v])

def paint_screen(state, scroll=0.0, touch=None, tap=0.0):
 global c, screen_id
 old = globals().get('c')
 a = np.empty((640, 360), np.uint32)
 su = make_surface(a, 360, 640)
 c = C.Context(su); c.select_font_face('DejaVu Sans', 0, 1)
 rect(0, 0, 360, 640, 0xfdfbf7)

 if state == 'payday':
  # Exact Part 1 V6 payday screen for bit-identical Frame 0 handoff!
  rect(0, 0, 360, 54, G); text('FIRST METRO BANK', 16, 28, 16, W, 250, 'left')
  rrect(16, 70, 328, 128, 10, 0xffffff, 1, GRID, 1.5)
  text('CHECKING ••4821', 30, 96, 14, INK, 280, 'left')
  text('Available balance', 30, 124, 15, INK, 280, 'left')
  text('$1,805.00', 30, 164, 34, G, 290, 'left')
  text('RECENT ACTIVITY', 20, 228, 13, INK, 280, 'left')
  rows = [('Paycheck Deposit', '+$1,850.00', G), ('Thread & Sole (1/4)', '−$25.00', R), ('Thread & Sole (1/4)', '−$20.00', R)]
  for i, (nm, val, col) in enumerate(rows):
   rrect(16, 246 + i*74, 328, 60, 8, 0xf2f0ea)
   text(nm, 28, 276 + i*74, 14, N, 195, 'left')
   text(val, 330, 276 + i*74, 16, col, 115, 'right')

 elif state == 'tire_pay':
  rect(0, 0, 360, 52, N); text('METRO AUTO SERVICE', 16, 26, 16, W, 260, 'left')
  rrect(16, 70, 328, 185, 10, 0xf2eee6, 1, GRID, 1.5)
  text('WORK ORDER #4182', 28, 96, 13, INK, 280, 'left')
  text('2× All-Season Tires', 28, 132, 19, N, 220, 'left'); text('$280', 332, 132, 20, N, 80, 'right')
  text('Mount & Balance', 28, 166, 17, INK, 220, 'left'); text('$40', 332, 166, 18, INK, 80, 'right')
  line(28, 196, 332, 196, GRID, 1.8)
  text('Total Due', 28, 228, 20, N, 160, 'left')
  if t >= 14.60: text('$320', 332, 228, 30, N, 110, 'right')
  if t >= 16.49:
   rrect(16, 280, 328, 152, 10, 0xe2f0e8, 1, G, 2.5)
   text('PAY IN 4 AVAILABLE', 30, 308, 14, G, 280, 'left')
   text('4 payments of $80', 30, 352, 26, N, 300, 'left')
   text('$80 today • 0% interest', 30, 392, 15, G, 290, 'left')
   rrect(20, 456, 320, 54, 9, G); text('PAY $80 TODAY', 180, 483, 18, W)

 elif state == 'sister_text':
  rect(0, 0, 360, 52, B); text('MESSAGES • SISTER', 16, 26, 16, W, 260, 'left')
  rrect(16, 84, 275, 108, 14, 0xe8eff5, 1, GRID, 1.5)
  text("Mom's espresso machine", 30, 114, 16, N, 245, 'left')
  text("is back in stock!!", 30, 140, 16, N, 245, 'left')
  text("Only 1 left near you", 30, 166, 14, R, 245, 'left')
  if t >= 33.80:
   rrect(16, 214, 275, 86, 14, 0xe8eff5, 1, GRID, 1.5)
   text("Order for pickup? I'll", 30, 244, 16, N, 245, 'left')
   text("send you my $80 next wk", 30, 272, 16, B, 245, 'left')
  if t >= 35.10:
   rrect(120, 326, 224, 58, 14, G)
   text("On it! Grabbing it now", 232, 355, 15, W, 200)

 elif state == 'espresso_shop':
  rect(0, 0, 360, 52, N); text('HOME & BREW', 16, 26, 17, W, 240, 'left')
  rrect(16, 66, 328, 184, 10, 0xeee8dc)
  # Vector countertop espresso machine
  rrect(112, 88, 136, 136, 10, 0x3b4856)
  rrect(126, 102, 108, 34, 6, 0xb8c2c9)
  rrect(152, 166, 56, 44, 6, 0xf8f3e8)
  rect(112, 212, 136, 16, 0x222a33)
  text('Countertop Espresso', 20, 278, 21, N, 320, 'left')
  if t >= 38.77: text('$160', 20, 314, 30, N, 120, 'left')
  if t >= 40.40: rrect(180, 296, 164, 32, 7, 0xfdf2f0, 1, R, 1.5); text('Only 1 left nearby', 262, 312, 13, R, 150)
  if t >= 43.49:
   rrect(16, 348, 328, 112, 10, 0xe2f0e8, 1, G, 2.5)
   text('Store Pickup Today', 30, 376, 15, N, 280, 'left')
   if t >= 44.86:
    text('$40 today', 30, 414, 30, G, 180, 'left')
    text('4 × $40 • 0% APR', 328, 414, 14, INK, 130, 'right')
   rrect(20, 480, 320, 54, 9, G); text('ORDER FOR PICKUP ($40)', 180, 507, 17, W)

 elif state == 'tracking':
  rect(0, 0, 360, 52, N); text('ORDER UPDATES', 16, 26, 16, W, 240, 'left')
  items = [('Metro Auto Tires', '$80 paid (1/4)', G), ('Espresso Pickup', '$40 paid (1/4)', G), ('Thread & Sole', 'Shipped • Track #8841', B)]
  for i, (nm, st, col) in enumerate(items):
   rrect(16, 74 + i*108, 328, 90, 10, 0xf2eee6, 1, GRID, 1.5)
   text(nm, 30, 106 + i*108, 18, N, 290, 'left')
   text(st, 30, 138 + i*108, 15, col, 290, 'left')

 elif state == 'grocery_app':
  rect(0, 0, 360, 52, G); text('FRESHDOOR GROCERY', 16, 26, 16, W, 260, 'left')
  items = [('Produce & Milk', '$28'), ('Chicken & Pasta', '$32'), ('Bread & Pantry', '$20')]
  for i, (nm, pr) in enumerate(items):
   rrect(16, 70 + i*64, 328, 52, 8, 0xf2eee6)
   text(nm, 28, 96 + i*64, 16, N, 210, 'left'); text(pr, 330, 96 + i*64, 18, N, 80, 'right')
  text('Cart Total', 20, 288, 19, INK, 160, 'left')
  if t >= 203.14: text('$80.00', 336, 288, 28, N, 120, 'right')
  if t >= 200.40:
   rrect(16, 322, 328, 126, 10, 0xe2f0e8, 1, G, 2.5)
   text('Pay in 4 Installments', 30, 352, 16, N, 290, 'left')
   if t >= 205.02:
    text('$20 today', 30, 396, 32, G, 190, 'left')
    text('4 × $20', 328, 396, 17, INK, 100, 'right')
   rrect(20, 468, 320, 54, 9, G); text('CHECKOUT • $20 TODAY', 180, 495, 17, W)

 elif state == 'jacket_side':
  rect(0, 0, 360, 52, N); text('THREAD & SOLE', 16, 26, 17, W, 240, 'left')
  rrect(16, 68, 156, 244, 10, 0xeee8dc, 1, B, 2)
  text('Sneakers', 94, 114, 17, N, 140)
  text('$100', 94, 154, 24, N, 120)
  rrect(28, 184, 132, 38, 7, 0xe2f0e8, 1, G, 1.5); text('$25 today', 94, 203, 15, G, 120)
  rrect(188, 68, 156, 244, 10, 0xeee8dc, 1, R, 2)
  text('Work Jacket', 266, 114, 17, N, 140)
  text('$80', 266, 154, 24, N, 120)
  rrect(200, 184, 132, 38, 7, 0xe2f0e8, 1, G, 1.5); text('+$20 today', 266, 203, 15, G, 120)
  if t >= 412.10:
   rrect(16, 336, 328, 106, 10, 0xe2f0e8, 1, G, 2.5)
   text('$75 kept in account today', 180, 376, 19, G, 300)
   text('Both items: $45 due today', 180, 412, 15, INK, 300)

 if touch is not None and tap > 0.05:
  tx, ty = touch
  rad = 14 + 14 * (1.0 - tap)
  c.save()
  c.set_source_rgba(*color(G), 0.25 * tap); c.arc(tx, ty, rad, 0, 2*pi); c.fill()
  c.set_source_rgba(*color(G), 0.85 * tap); c.set_line_width(3.0); c.arc(tx, ty, rad, 0, 2*pi); c.stroke()
  c.set_source_rgba(*color(G), 0.90 * tap); c.arc(tx, ty, 5.0, 0, 2*pi); c.fill()
  c.restore()

 rect(0, 602, 360, 38, N); text('◀     ━━━     ●', 180, 621, 13, W)
 su.flush(); screen_id = tex0(360, 640, a.ctypes.data, screen_id); c = old
 return screen_id

def phone(state, scroll=0.0, touch=None, tap=0.0, s=1.0, pos=None, pitch=.77):
 x, y, z = pos if pos is not None else PHONE
 w = .155*s; h = .275*s
 bevel(x, y, z, w, .021*s, h, N, 0, pitch, .016*s)
 def p(U, V):
  return (x + U, y + .012*s*cos(pitch) - V*sin(pitch), z + .012*s*sin(pitch) + V*cos(pitch))
 sid = paint_screen(state, scroll, touch, tap)
 X = w * .465; Z = h * .465
 pts = [p(X, Z), p(-X, Z), p(-X, -Z), p(X, -Z)]
 quad0(sid, *[val for v in pts for val in v])

# =====================================================================
# MODE A 3D SCENES
# =====================================================================
def handoff_apt(a, b):
 # BIT-IDENTICAL FRAME 0 to Part 1 V6 handoff_final.png, then glides smoothly!
 global t
 real_t = t
 u_p1 = smooth((P1_END_T - 445.0) / 5.0)
 cam0 = mix((3.7, -5.5, 2.75), (2.7, -5.4, 2.45), u_p1)
 u = q(a, b)
 cam(mix(cam0, (2.35, -5.25, 2.38), u), (0, -.03, .96), 3.65, True)
 t = P1_END_T + real_t
 apt()
 actor(0, 0, 0, seat=True, seat_z=0.56, activity='phone', expr='pleased')
 phone('payday', 0.0, None, 0.0)
 t = real_t

def apt_evening(a, b):
 u = q(a, b)
 cam(mix((3.5, -5.3, 2.65), (2.6, -5.0, 2.40), u), (0, -.15, .92), 3.65, True)
 apt()
 # Espresso machine box & car keys resting FLUSH on coffee table (z = 0.48)!
 carton(-.15, -1.42, .48, .44, .34, .32, 0x7c5c42)
 box(.22, -1.32, .492, .11, .06, .022, N)
 actor(0, 0, 0, seat=True, seat_z=0.56, activity='phone', expr='pleased')
 phone('tracking', 0.0, None, 0.0)

def phone_pov(a, b, state):
 u = q(a, b)
 touch = None; tap = 0.0
 if state == 'tire_pay' and t >= 17.50:
  touch = (180, 483); tap = max(0.0, 1.0 - abs(t - 18.10) / 0.45)
 elif state == 'espresso_shop' and t >= 45.20:
  touch = (180, 507); tap = max(0.0, 1.0 - abs(t - 45.80) / 0.45)
 elif state == 'grocery_app' and t >= 205.20:
  touch = (180, 495); tap = max(0.0, 1.0 - abs(t - 205.80) / 0.45)
 sway_x = .010 * sin((t - a) * 1.4)
 sway_y = .007 * cos((t - a) * 1.1)
 pov_pos = (.005, -.38, 1.38)
 # Aim slightly below phone center with wider extent so 100% of phone clears bottom subtitle pill!
 cam(mix((.04 + sway_x, .16 + sway_y, 3.88), (.10 + sway_x, .20 + sway_y, 3.78), u), (.005, -.42, 1.36), .49, True)
 apt()
 phone(state, 0.0, touch, tap, s=1.04, pos=pov_pos, pitch=.72)

def auto_shop(a, b, variant='wide'):
 u = q(a, b)
 if variant == 'tire_close':
  # Unobstructed 3/4 close-up: mechanic on left, worn front-left tire center, Maya on right (ZERO backs to camera!)
  cam(mix((-.45, -4.35, 1.85), (-.05, -3.95, 1.72), u), (-.65, .05, .82), 3.35, True)
 elif variant == 'alt':
  cam(mix((1.85, -6.10, 2.55), (1.15, -5.65, 2.38), u), (.10, .65, 1.25), 5.95, True)
 else:
  cam(mix((2.20, -6.40, 2.68), (1.40, -5.85, 2.45), u), (.10, .65, 1.28), 6.20, True)

 floor(12, 9, 0xb8bec2)
 box(0, 3.0, 1.8, 12, .16, 3.6, 0xdce2e6)
 # 3D AUTO SERVICE sign cleanly framed inside 16:9 safe area!
 bevel(.15, 2.84, 1.98, 2.85, .08, .90, N, r=.02)
 sign3d(.15, 2.79, 1.98, 2.70, .78, 'AUTO SERVICE', 'TIRES • ALIGNMENT', 0xf8f3e8, N, R)
 # Red rolling tool chest & stacked spare tires cleanly inside frame
 bevel(2.35, 2.15, .58, 1.05, .58, 1.16, R, r=.025)
 for k in range(3): box(2.35, 1.84, .25 + k*.30, .88, .03, .22, 0xe8e4dc)
 for k in range(3): cyl(-2.35, 2.05, .14 + k*.26, .34, .34, .24, 0x24282e, 0)

 # Sedan parked facing -x at (0.35, 0.85) -> front-left tire is at (-0.83, 0.03, 0.34), 100% open to camera!
 sedan(.35, .85, 0.0, 0x335d85, worn_fl=True, facing=-1)
 # Mechanic crouches to the LEFT of the tire facing 3/4 toward tire & camera (face & pointing hand 100% visible!)
 myaw = face_toward((-1.62, -.12), (-.83, .03))
 actor(-1.62, -.12, 1, myaw, bend=0.62, hand_target=(.18, -.36, .48 + .02*sin(t*3.0)), expr='talking')
 # Maya stands cleanly to the RIGHT-REAR of the tire facing 3/4 toward the tire & mechanic (face visible, tire 100% clear!)
 ayaw = face_toward((.35, -.38), (-.83, .03))
 actor(.35, -.38, 0, ayaw, expr='focused' if variant == 'alt' else 'worried')

def grocery_aisle(a, b):
 u = q(a, b)
 cam(mix((3.0, -4.4, 2.55), (2.1, -3.9, 2.30), u), (0, .35, 1.10), 4.10, True)
 floor(10, 8, 0xd9d5cc)
 box(0, 2.4, 1.7, 10, .14, 3.4, 0xf2eee6)
 # Stocked supermarket shelves along back wall (y=1.85, front face y=1.52)
 for sx in [-2.3, 0.0, 2.3]:
  for p in [-1, 1]: box(sx + p*1.05, 1.85, 1.15, .06, .65, 2.3, 0x4b5863)
  for tier in range(4):
   z = .25 + tier*.56; box(sx, 1.85, z, 2.1, .65, .05, 0xe8e4dc)
   for j in range(5):
    bx = sx - .80 + j*.40
    col = [R, B, G, Y, 0xc77d38][(j + tier) % 5]
    bevel(bx, 1.72, z + .16, .26, .22, .26, col, r=.015)

 # Real hollow-basket shopping cart with wire rails, push handle & 4 caster wheels flush on z=0.0!
 cx, cy = -.68, .25
 for wx in [-.34, .34]:
  for wy in [-.22, .22]:
   cyl(cx + wx, cy + wy, .06, .06, .06, .04, 0x262b30, 1)
   box(cx + wx, cy + wy, .26, .032, .032, .38, 0x7c868e)
 # Bottom wire tray
 box(cx, cy, .46, .74, .48, .035, 0x8e98a0)
 # Hollow basket rails (4 perimeter walls + top rim so groceries sit visibly INSIDE!)
 for rz in [.58, .76]:
  box(cx, cy - .23, rz, .74, .025, .030, 0x8e98a0)
  box(cx, cy + .23, rz, .74, .025, .030, 0x8e98a0)
  box(cx - .36, cy, rz, .025, .48, .030, 0x8e98a0)
  box(cx + .36, cy, rz, .025, .48, .030, 0x8e98a0)
 for wx in [-.36, .36]:
  for wy in [-.23, .23]:
   box(cx + wx, cy + wy, .62, .030, .030, .34, 0x7c868e)
 # Red push-handle bar on the right (+x) end of cart
 for wy in [-.22, .22]:
  box(cx + .42, cy + wy, .86, .14, .030, .20, 0x7c868e)
 cyl(cx + .48, cy, .94, .028, .028, .48, R, 1)
 # Groceries resting visibly INSIDE the hollow basket
 bevel(cx - .16, cy, .62, .24, .22, .28, G, r=.015)
 bevel(cx + .10, cy + .04, .60, .22, .20, .24, Y, r=.015)

 # Maya stands at (0.35, 0.92) — 3/4 view toward cart, then reaches smoothly right-up onto the shelf at y=1.52!
 if t < 195.12:
  myaw = face_toward((.35, .92), (-.40, .25))
  hL, hR = actor(.35, .92, 0, myaw, hand_target=(.14, -.34, 1.14), left_target=(-.12, -.34, 1.14), expr='worried')
  bevel(hL[0], hL[1], hL[2] + .02, .10, .022, .18, N, myaw, .65, .01)
 else:
  # Turns 3/4 toward the right shelf bay (face remains 3/4 visible to camera!) & sets red box flush on shelf tier 2 (z=1.37)
  p_put = q(195.12, 196.65)
  myaw = lerp(face_toward((.35, .92), (-.40, .25)), face_toward((.35, .92), (.92, 1.48)), q(195.12, 195.55))
  hL, hR = actor(.35, .92, 0, myaw, hand_target=(.18, -.44, lerp(.98, 1.44, p_put)), expr='worried')
  bevel(hR[0], hR[1], hR[2] + .02, .22, .16, .24, R, myaw, 0, .015)

 # Background shopper at far left
 actor(-2.2, .45, 2, face_toward((-2.2, .45), (-2.2, 1.8)), expr='neutral')

def morning_drive(a, b):
 u = q(a, b)
 cx = lerp(-3.6, 3.2, u)
 cam((cx - 1.2, -5.8, 2.35), (cx + .4, -.3, .85), 5.6, False)
 # Grounded paved asphalt street, curb, sidewalk, grass & houses!
 box(0, -.5, -.14, 24, 4.4, .20, 0x4f565e)
 for i in range(-10, 11, 2): box(i, -.5, -.035, 1.0, .14, .01, Y)
 box(0, 2.1, -.10, 24, 1.2, .16, 0xcac6bc)
 box(0, 4.6, -.12, 24, 4.4, .18, 0x6ba655)
 for hx in [-4.5, 1.5, 7.5]:
  box(hx, 4.5, 1.4, 3.4, 2.4, 2.8, 0xe8d5bc)
  box(hx, 4.5, 2.95, 3.7, 2.7, .35, 0x5c4636)
  window(hx, 3.28, 1.5, 1.2, 1.0)
 for tx in [-7.0, -1.5, 4.5]: tree(tx, 3.6, 0.95)
 # Maya's sedan driving strictly FORWARD (+x, headlights in front!) in right-hand lane y=-1.55 (100% clear of yellow center line!)
 sedan(cx, -1.55, 0.0, 0x335d85, worn_fl=False, facing=1, driver=True)

# =====================================================================
# MODE B DIAGRAMS — CHAIN-REACTION MOTION, ZERO PPT BOXES, ZERO SPOILERS
# =====================================================================
def amount(v, x, y, k=N, size=48): text(v, x, y, size, k, 350)

def arrow(x1, y1, x2, y2, k, u=1.0, lw=5.5):
 u = cl(u)
 if u <= 0.01: return
 xx = lerp(x1, x2, u); yy = lerp(y1, y2, u)
 line(x1, y1, xx, yy, k, lw)
 if u > .82:
  a = math.atan2(y2 - y1, x2 - x1)
  line(xx, yy, xx - 16*cos(a - .48), yy - 16*sin(a - .48), k, lw)
  line(xx, yy, xx - 16*cos(a + .48), yy - 16*sin(a + .48), k, lw)

def node(x, y, label, k, w=250, h=96, u=1.0):
 u = cl(u)
 if u <= 0.01: return
 y_off = (1.0 - u) * 22.0
 rrect(x - w/2, y - h/2 + y_off, w, h, 14, 0xffffff, u, k, 3.2)
 if u > 0.35: text(label, x, y + y_off, 23, k, w - 24)

def clipped_bar_text(x, y, bw, bh, v, size, k=W):
 if bw < 32: return
 c.save(); c.rectangle(x + 4, y, max(0, bw - 8), bh); c.clip()
 text(v, x + bw/2, y + bh/2, size, k, max(20, bw - 14))
 c.restore()

def diagram(kind):
 cream_stage()

 if kind == 'ten_shifts':
  text('Two Weeks Without a Car vs. $80 Today', 640, 72, 31, N)
  days = ['Mon', 'Tue', 'Wed', 'Thu', 'Fri'] * 2
  for i, d in enumerate(days):
   st = 19.30 + i * 0.42
   if t < st: continue
   u = qo(st, st + 0.45)
   col_i = i % 5; row_i = i // 5
   x = 175 + col_i * 190; y = 148 + row_i * 140
   is_ok = (t >= 27.10)
   rrect(x, y + (1-u)*18, 165, 110, 12, 0xe2f0e8 if is_ok else 0xfdf2f0, u, G if is_ok else R, 2.5)
   text(f'Shift {i+1}', x + 82, y + 36 + (1-u)*18, 17, INK)
   text(d, x + 82, y + 72 + (1-u)*18, 26, G if is_ok else R)
  if t >= 25.73 and t < 27.10:
   pill('10 work shifts to cover without a car', 640, 470, R, W, 23, 28, 48)
  if t >= 27.10:
   pill('$80 today → Car ready for Monday morning', 640, 470, G, W, 24, 28, 50)

 elif kind == 'friday_stack':
  text('Three Stores in One Afternoon', 640, 68, 32, N)
  cols = [
   ('Today', 61.24, G),
   ('Week 2', 65.08, R),
   ('Week 4', 68.76, R),
   ('Week 6', 70.68, R),
  ]
  segs = [('$45 Clothes', 45, B), ('$80 Tires', 80, N), ('$40 Espresso', 40, Y)]
  base_y = 470; sc = 1.65
  for ci, (lbl, st, hdr_c) in enumerate(cols):
   if t < st: continue
   x = 155 + ci * 255
   u = qo(st, st + 0.75)
   y_cur = base_y
   for nm, val, col in segs:
    h = val * sc * u
    rrect(x, y_cur - h, 200, max(4, h - 4), 7, col)
    if u > 0.65: clipped_bar_text(x, y_cur - h, 200, h - 4, nm if ci == 0 else f'${val}', 18, W if col != Y else N)
    y_cur -= h
   text('$165', x + 100, y_cur - 24, 30, hdr_c)
   text(lbl, x + 100, base_y + 30, 22, hdr_c)
  if t >= 74.36:
   line(410, 528, 1120, 528, R, 4.5)
   pill('$495 of future income committed (3 × $165)', 765, 568, R, W, 23, 26, 46)

 elif kind == 'sister_lump':
  text('One Lump Sum In, Three Bills Still Coming', 640, 68, 30, N)
  # Checking account tank on left
  text('Checking Account', 310, 134, 24, N)
  rrect(155, 162, 310, 320, 14, 0xffffff, 1, N, 3)
  # Base balance + $80 Tuesday drop-in that drains into Gas & Dinner!
  u_in = qo(80.50, 82.00)
  u_gas = qo(96.52, 98.00)
  u_din = qo(98.28, 99.60)
  fill_h = 150 + 115 * u_in - 65 * u_gas - 55 * u_din
  rrect(163, 474 - fill_h, 294, fill_h, 10, B if t >= 92.72 else G)
  if t >= 80.50 and t < 92.72:
   pill('+$80 from sister (Tue)', 310, 215, G, W, 19, 18, 38)
  elif t >= 92.72:
   text('Mixed into balance', 310, 474 - fill_h/2, 20, W, 260)
  if t >= 96.52:
   arrow(470, 360, 575, 360, R, u_gas, 4.5); text('Gas', 625, 360, 21, R, 100)
  if t >= 98.28:
   arrow(470, 425, 575, 425, R, u_din, 4.5); text('Dinner', 640, 425, 21, R, 120)

  # Right side: 3 remaining $40 espresso bills still scheduled!
  if t >= 85.96:
   text('Remaining Espresso Bills', 945, 134, 24, R)
   for i, wk in enumerate(['Week 2', 'Week 4', 'Week 6']):
    st = 86.50 + i * 0.55
    if t < st: continue
    u = qo(st, st + 0.45)
    yy = 175 + i * 104 + (1-u)*16
    rrect(765, yy, 360, 82, 12, 0xfdf2f0, u, R, 2.5)
    text(wk, 815, yy + 41, 20, INK, 110, 'left')
    text('−$40 due', 1095, yy + 41, 26, R, 150, 'right')
  if t >= 102.04:
   pill('Lump sum spent today • Bills keep arriving for a month', 640, 558, R, W, 21, 24, 44)

 elif kind == 'cfpb_stack':
  text('Loan Stacking — CFPB Study (2022)', 640, 66, 31, N)
  if t >= 109.24 and t < 118.44:
   pill('LOAN STACKING: Multiple open plans at once', 640, 126, R, W, 23, 26, 46)
  # 100-tile grid (10x10)
  u_grid = qo(111.78, 113.50)
  u_63 = qo(119.46, 122.00)
  u_33 = qo(126.04, 127.80)
  n63 = int(round(63 * u_63)) if t >= 119.46 else 0
  n33 = int(round(33 * u_33)) if t >= 126.04 else 0
  for i in range(100):
   gx = 165 + (i % 10) * 44; gy = 175 + (i // 10) * 38
   if i < n33: col = R
   elif i < n63: col = G
   else: col = 0xddd6c8
   rrect(gx, gy, 34, 28, 5, col, u_grid)
  if t >= 119.46:
   rrect(665, 195, 455, 130, 14, 0xffffff, qo(119.46, 120.2), G, 3)
   amount('63%', 760, 260, G, 54)
   text('Had 2+ loans open', 980, 242, 22, N, 240)
   text('at the same time', 980, 276, 20, INK, 240)
  if t >= 126.04:
   rrect(665, 360, 455, 130, 14, 0xffffff, qo(126.04, 126.8), R, 3)
   amount('~1/3', 760, 425, R, 52)
   text('Used more than one', 980, 407, 22, N, 240)
   text('BNPL provider', 980, 441, 20, INK, 240)

 elif kind == 'one_card':
  text('Three Scattered Schedules, One Debit Card', 640, 68, 31, N)
  sources = [
   (230, 'Tires App', '$80 due', B, 131.76),
   (640, 'Clothes App', '$45 due', G, 135.40),
   (1050, 'Email Receipt', 'Buried in inbox ($40)', Y, 137.97),
  ]
  for sx, title, sub_t, col, st in sources:
   if t < st: continue
   u = qo(st, st + 0.55)
   rrect(sx - 155, 145 + (1-u)*20, 310, 128, 12, 0xffffff, u, col, 3)
   text(title, sx, 192 + (1-u)*20, 24, N, 280)
   text(sub_t, sx, 234 + (1-u)*20, 19, col if col != Y else INK, 280)
   if t >= 144.92:
    arrow(sx, 282, 640, 406, R, qo(144.92, 146.40), 4.5)
  if t >= 144.92:
   uc = qo(144.92, 145.70)
   rrect(440, 412 + (1-uc)*18, 400, 145, 16, N, uc)
   rrect(472, 452 + (1-uc)*18, 56, 40, 6, Y, uc)
   text('DEBIT CARD •••• 4821', 640, 520 + (1-uc)*18, 22, W, 340)

 elif kind == 'payday_crunch':
  text('Payday Morning: What Is Left by Breakfast', 640, 66, 30, N)
  # Base bar scale: $400 = 380 px (0.95 px/$)
  base_y = 525; sc = 0.92; bx = 250; bw = 260
  if t >= 156.12:
   u400 = qo(156.12, 157.40)
   h400 = 400 * sc * u400
   rrect(bx, base_y - h400, bw, h400, 10, B)
   text('$400 left after rent', bx + bw/2, base_y - h400 - 24, 21, B)
  if t >= 160.21:
   y300 = base_y - 300 * sc
   dashed_line(180, y300, 745, y300, N, 2.8, (8, 6), 0.85)
   # Placed cleanly in open whitespace to the right of the $400 bar (ZERO collision!)
   text('$300 ordinary expenses', 528, y300 - 16, 18, N, 225, 'left')
  # Slice off -$45 (167.48), -$80 (169.55), -$40 (171.16)
  ded = [('$45 Clothes', 45, 167.48), ('$80 Tires', 80, 169.55), ('$40 Espresso', 40, 171.16)]
  y_top = base_y - 400 * sc
  for i, (nm, val, st) in enumerate(ded):
   if t >= st:
    u = qo(st, st + 0.65)
    h = val * sc * u
    rrect(bx, y_top, bw, h, 6, R)
    if u > 0.55: clipped_bar_text(bx, y_top, bw, h, f'−{nm}', 19, W)
    y_top += val * sc
  if t >= 175.00:
   # Remaining $235 highlight
   rrect(bx, base_y - 235 * sc, bw, 235 * sc, 8, G)
   text('$235 left', bx + bw/2, base_y - 118 * sc, 30, W)
  if t >= 179.84:
   # -$65 short gap between $235 and $300 line!
   rrect(bx + bw + 30, base_y - 300 * sc, 210, 65 * sc, 8, 0xfdf2f0, 1, R, 3)
   text('−$65 SHORT', bx + bw + 135, base_y - 267 * sc, 25, R)
  if t >= 182.20:
   # 3 Green checkmarks for lenders!
   text('Lender Status', 960, 145, 24, G)
   for i, nm in enumerate(['Clothes Lender', 'Tire Lender', 'Espresso Lender']):
    st = 182.40 + i * 0.45
    if t < st: continue
    u = qo(st, st + 0.45)
    yy = 188 + i * 98 + (1-u)*14
    rrect(775, yy, 370, 78, 12, 0xe2f0e8, u, G, 2.5)
    text(f'✓  {nm}: Paid on time', 960, yy + 39, 20, G, 340)

 elif kind == 'grocery_trade':
  text('Plugging a $65 Gap With Grocery Installments', 640, 70, 30, N)
  if t < 210.68:
   u = qo(206.40, 207.80)
   rrect(240, 210, 800, 96, 12, 0xe8dfd0)
   rrect(240, 210, 200 * u, 96, 10, R); clipped_bar_text(240, 210, 200 * u, 96, '$20 today', 24, W)
   rrect(444, 210, 596 * u, 96, 10, G); clipped_bar_text(444, 210, 596 * u, 96, '+$60 freed up today', 28, W)
   pill('Almost exactly the $65 you were missing', 640, 388, G, W, 23, 26, 48)
  else:
   u1 = qo(210.68, 211.70)
   rrect(120, 160 + (1-u1)*20, 480, 320, 16, 0xffffff, u1, B, 3)
   text('LAST WEEK: TIRES', 360, 215 + (1-u1)*20, 24, B)
   amount('Years', 360, 315 + (1-u1)*20, B, 56)
   text('of daily driving value', 360, 395 + (1-u1)*20, 22, INK)
   if t >= 215.80:
    u2 = qo(215.80, 216.80)
    rrect(680, 160 + (1-u2)*20, 480, 320, 16, 0xfdf2f0, u2, R, 3)
    text('THIS WEEK: GROCERIES', 920, 215 + (1-u2)*20, 24, R)
    amount('Thursday', 920, 315 + (1-u2)*20, R, 52)
    text('Eaten before payment 2 hits', 920, 395 + (1-u2)*20, 21, R)

 elif kind == 'messy_calendar':
  text('When Payments Hit Every Friday', 640, 62, 31, N)
  # 8 consecutive Fridays (Wk 0 .. Wk 7)
  for i in range(8):
   x = 76 + i * 144
   is_pay = (i % 2 == 0)
   rrect(x, 128, 128, 330, 10, 0xffffff, 1, G if is_pay else GRID, 2.2)
   rect(x, 128, 128, 38, G if is_pay else INK)
   text(f'Wk {i}', x + 64, 147, 17, W)
   if is_pay:
    pill('PAYDAY', x + 64, 194, G, W, 12, 10, 24)
   # Original 3 bills on Wk 0, 2, 4, 6
   if t >= 222.24 and is_pay and i <= 6:
    u = qo(222.24 + i*0.18, 222.90 + i*0.18)
    rrect(x + 10, 226, 108, 76 * u, 7, B)
    if u > 0.6: text('$165', x + 64, 264, 22, W)
   # Grocery $20 payments on Wk 1, 3, 5, 7 (plus hangs past Tires end!)
   if t >= 225.38 and not is_pay:
    u = qo(225.38 + i*0.22, 226.10 + i*0.22)
    rrect(x + 10, 324, 108, 76 * u, 7, R)
    if u > 0.6: text('$20', x + 64, 362, 22, W)
  if t >= 229.92 and t < 234.88:
   pill('Money out EVERY Friday • Paycheck only every OTHER Friday', 640, 524, R, W, 21, 24, 46)
  if t >= 234.88:
   pill('Tires paid off at Wk 6 — still 2 grocery payments left!', 640, 524, R, W, 22, 26, 46)

 elif kind == 'fed_survey':
  text('Federal Reserve Survey (2025)', 640, 68, 32, N)
  if t < 248.64:
   u_intro = qo(240.60, 242.20)
   rrect(210, 180 + (1-u_intro)*24, 860, 270, 16, 0xffffff, u_intro, B, 3)
   text('U.S. HOUSEHOLD SURVEY • 2025', 640, 240 + (1-u_intro)*24, 22, B)
   text('How often do BNPL users run into trouble?', 640, 315 + (1-u_intro)*24, 28, N, 780)
   rrect(300, 378 + (1-u_intro)*24, 680 * qo(242.64, 247.50), 18, 9, G)
  rows = [
   ('Used BNPL in past year', '16%', 16, B, 248.64),
   ('Of users: Paid late (1 in 4)', '25%', 25, Y, 255.39),
   ('Of users: Bank overdraft / NSF fee', '11%', 11, R, 259.12),
  ]
  for i, (lbl, pct_s, pct, col, st) in enumerate(rows):
   if t < st: continue
   u = qo(st, st + 0.85)
   y = 165 + i * 140
   text(lbl, 160, y - 24, 24, N, 650, 'left')
   rrect(160, y, 820, 64, 9, 0xe8dfd0)
   bw = max(80, 820 * (pct / 35.0) * u)
   rrect(160, y, bw, 64, 9, col)
   amount(pct_s, 1055, y + 32, col if col != Y else N, 42)

 elif kind == 'bank_fee':
  text('Zero Lender Fees ≠ Zero Bank Fees', 640, 70, 31, N)
  node(240, 275, '0% APR • $0 Late Fee', G, 310, 96, qo(266.00, 267.00))
  if t >= 271.00:
   arrow(405, 275, 575, 275, R, qo(271.00, 272.60), 5.5)
   text('Auto-debit', 490, 236, 19, R)
  if t >= 272.50:
   node(715, 275, 'Low Checking', B, 250, 96, qo(272.50, 273.30))
  if t >= 274.56:
   arrow(845, 275, 980, 275, R, qo(274.56, 275.80), 5.5)
   rrect(985, 212, 225, 126, 14, 0xfdf2f0, 1, R, 3.5)
   text('BANK FEE', 1097, 256, 25, R)
   text('Overdraft / NSF', 1097, 298, 19, INK)

 elif kind == 'grocery_loop':
  text('Correlation vs. Causation', 640, 72, 32, N)
  node(310, 310, 'Tight Grocery Budget', B, 320, 110, qo(278.92, 280.00))
  node(970, 310, 'Uses $20 Installments', R, 320, 110, qo(281.40, 282.50))
  if t >= 289.68:
   arrow(480, 278, 800, 278, B, qo(289.68, 291.20), 5.0)
   text('Makes $20 first payment useful', 640, 242, 19, B)
  if t >= 297.48:
   arrow(800, 342, 480, 342, R, qo(297.48, 299.00), 5.0)
   text('Adds overlapping bills & fee risk', 640, 380, 19, R)
  if t >= 299.96:
   pill('Survey captures both — not which came first', 640, 495, N, W, 22, 26, 46)

 elif kind == 'savings_win':
  text('Same $320 Bill — With Savings Ready', 640, 68, 31, N)
  # Savings tank stays full on left!
  text('Emergency Savings', 300, 138, 24, G)
  rrect(160, 168, 280, 310, 14, 0xffffff, 1, G, 3)
  u_sav = qo(311.51, 313.00)
  rrect(168, 470 - 270*u_sav, 264, 270*u_sav, 10, G)
  if u_sav > 0.5: text('INTACT', 300, 335, 32, W)
  # 4 x $80 covered smoothly from paychecks on right
  text('4 × $80 Covered by Paychecks', 860, 138, 24, B)
  for i in range(4):
   yy = 178 + i * 76
   rrect(620, yy, 480, 58, 10, 0xe2f0e8, 1, G, 2)
   text(f'Payment {i+1}: $80', 655, yy + 29, 21, N, 200, 'left')
   text('0% interest • $0 fee', 1075, yy + 29, 17, G, 220, 'right')

 elif kind == 'six_weeks_win':
  text('Six Weeks Later: When Financing Works', 640, 70, 31, N)
  u_top = qo(334.48, 336.40)
  rrect(230, 114, 820 * u_top, 46, 10, 0xe2f0e8, u_top, G, 2.2)
  if u_top > 0.55:
   text('$320 paid in full  •  $0 interest  •  $0 late fees', 640, 137, 21, G, 780)
  cards = [
   (230, 'Auto Shop', 'Got the sale', B, 338.16),
   (640, 'Lender', 'Earned its fee', G, 339.60),
   (1050, 'You', '$320 total • Savings intact', N, 341.26),
  ]
  for x, nm, sub_t, col, st in cards:
   if t < st: continue
   u = qo(st, st + 0.55)
   rrect(x - 160, 195 + (1-u)*22, 320, 185, 14, 0xffffff, u, col, 3.2)
   text('✓', x, 245 + (1-u)*22, 38, G)
   text(nm, x, 294 + (1-u)*22, 26, col, 280)
   text(sub_t, x, 338 + (1-u)*22, 19, INK, 280)
  if t >= 347.76:
   pill('The harder question: what would you have bought without it?', 640, 480, N, W, 22, 26, 48)

 elif kind == 'tires_vs_jacket':
  text('Necessary Purchase vs. Extra Purchase', 640, 70, 31, N)
  u1 = qo(352.04, 353.20)
  rrect(120, 165 + (1-u1)*20, 480, 320, 16, 0xffffff, u1, B, 3)
  text('WORN TIRES ($320)', 360, 220 + (1-u1)*20, 25, B)
  text('Needed the car for work', 360, 305 + (1-u1)*20, 24, N)
  pill('Payment button changed nothing', 360, 405 + (1-u1)*20, B, W, 18, 20, 40)
  if t >= 361.16:
   u2 = qo(361.16, 362.30)
   rrect(680, 165 + (1-u2)*20, 480, 320, 16, 0xfdf2f0, u2, R, 3)
   text('CANVAS JACKET ($80)', 920, 220 + (1-u2)*20, 25, R)
   text('Comfortable leaving it', 920, 305 + (1-u2)*20, 24, N)
   pill('Only bought after splitting', 920, 405 + (1-u2)*20, R, W, 18, 20, 40)

 elif kind == 'budget_jobs':
  text('Every Dollar of Your $100 Has a Job', 640, 66, 31, N)
  u0 = qo(364.84, 366.00)
  # $100 bar splits into $25 today + $75 reserved!
  if t < 379.28:
   rrect(240, 175, 800 * u0, 88, 10, B)
   if u0 > 0.5: text('$100 Set Aside for Sneakers', 640, 219, 28, W)
  else:
   u_sp = qo(379.28, 380.80)
   rrect(240, 175, 200, 88, 10, G); text('$25 Today', 340, 219, 23, W)
   rrect(448 + 16 * u_sp, 175, 576, 88, 10, N)
   text('$75 Reserved (Next 3 Payments)', 752, 219, 23, W)
  if t >= 384.88:
   pill('LOCKED — $0 left for extras', 640, 310, N, W, 20, 24, 40)
  if t >= 389.08:
   # Jacket +$20 / +$60 card slides in and bumps against real expenses!
   uj = qo(389.08, 390.50)
   rrect(160, 375 + (1-uj)*25, 340, 130, 14, 0xfdf2f0, uj, R, 3)
   text('Add Jacket?', 330, 415 + (1-uj)*25, 24, R)
   text('+$20 today • +$60 later', 330, 462 + (1-uj)*25, 20, INK)
  if t >= 398.63:
   arrow(512, 440, 628, 440, R, qo(398.63, 399.80), 5.0)
   for i, (nm, st) in enumerate([('Groceries', 399.60), ('Gas', 401.20), ('Mechanic', 402.40)]):
    if t < st: continue
    u = qo(st, st + 0.45)
    yy = 368 + i * 54
    rrect(645, yy, 460 * u, 44, 8, B)
    if u > 0.55: text(f'Competes with: {nm}', 875, yy + 22, 19, W)

 elif kind == 'twice_finale':
  # Final mental accounting payoff: $75 feels available twice!
  text('The Same $75 Feels Available Twice', 640, 76, 32, N)
  u0 = qo(414.88, 416.20)
  rrect(470, 155 + (1-u0)*18, 340, 112, 16, G, u0)
  text('$75 Kept Today', 640, 211 + (1-u0)*18, 34, W)
  if t >= 419.72:
   u1 = qo(419.72, 420.90)
   arrow(545, 276, 330, 392, B, u1, 5.5)
   if u1 > 0.55:
    node(310, 455, '1. Finish paying for the shoes', B, 430, 108, qo(420.20, 421.00))
  if t >= 421.88:
   u2 = qo(421.88, 423.00)
   arrow(735, 276, 950, 392, R, u2, 5.5)
   if u2 > 0.55:
    node(970, 455, '2. Buy something else', R, 430, 108, qo(422.30, 423.10))
 else:
  raise ValueError(kind)

# Exact word-boundary shot plan for Part 2 (starts bit-identical to Part 1 V6 handoff_final.png!)
SHOTS = [
 (0.00,   'handoff',    'apt'),
 (1.44,   'auto_shop',  'wide'),
 (5.40,   'auto_shop',  'tire_close'),
 (11.56,  'phone',      'tire_pay'),
 (18.84,  'd',          'ten_shifts'),
 (30.08,  'phone',      'sister_text'),
 (36.10,  'phone',      'espresso_shop'),
 (48.88,  'apt_eve',    ''),
 (55.55,  'd',          'friday_stack'),
 (79.72,  'd',          'sister_lump'),
 (105.84, 'd',          'cfpb_stack'),
 (129.08, 'd',          'one_card'),
 (152.24, 'd',          'payday_crunch'),
 (187.84, 'grocery',    ''),
 (197.06, 'phone',      'grocery_app'),
 (206.40, 'd',          'grocery_trade'),
 (219.92, 'd',          'messy_calendar'),
 (240.60, 'd',          'fed_survey'),
 (266.00, 'd',          'bank_fee'),
 (278.92, 'd',          'grocery_loop'),
 (302.28, 'auto_shop',  'alt'),
 (311.51, 'd',          'savings_win'),
 (317.88, 'auto_shop',  'tire_close'),
 (320.80, 'd',          'savings_win'),
 (327.16, 'drive',      ''),
 (334.48, 'd',          'six_weeks_win'),
 (352.04, 'd',          'tires_vs_jacket'),
 (364.84, 'd',          'budget_jobs'),
 (407.03, 'phone',      'jacket_side'),
 (414.88, 'd',          'twice_finale'),
]
STARTS = [x[0] for x in SHOTS]

def draw(T, w):
 global t, buf, WIDTH, HEIGHT, c
 t = T; WIDTH = w; HEIGHT = w * 9 // 16
 buf = np.empty((HEIGHT, w), np.uint32)
 i = max(0, bisect.bisect_right(STARTS, t) - 1)
 a, kind, mode = SHOTS[i]
 b = STARTS[i + 1] if i + 1 < len(SHOTS) else DUR
 if kind == 'd':
  buf.fill(0xfff8f3e8)
 else:
  if kind == 'handoff': handoff_apt(a, b)
  elif kind == 'auto_shop': auto_shop(a, b, mode)
  elif kind == 'phone': phone_pov(a, b, mode)
  elif kind == 'apt_eve': apt_evening(a, b)
  elif kind == 'grocery': grocery_aisle(a, b)
  elif kind == 'drive': morning_drive(a, b)
  finish()
 surface = make_surface(buf, w, HEIGHT)
 c = C.Context(surface); c.scale(w / 1280.0, w / 1280.0); c.select_font_face('DejaVu Sans', 0, 1)
 if kind == 'd': diagram(mode)
 j = bisect.bisect_right(START, t) - 1
 if j >= 0:
  aa, bb, v = CAP[j]
  if t <= bb + .32:
   c.set_font_size(27); _, _, tw, _, _, _ = c.text_extents(v)
   ww = min(1170, tw + 46)
   rrect(640 - ww/2, 648, ww, 52, 12, N, .96)
   text(v, 640, 674, 27, W, ww - 24)
 surface.flush()
 return buf

if __name__ == '__main__':
 if sys.argv[1] == 'still':
  from PIL import Image
  for arg in sys.argv[2:]:
   a = draw(float(arg), 960)
   Image.fromarray(np.stack(((a >> 16) & 255, (a >> 8) & 255, a & 255), 2).astype('uint8')).save('/tmp/eco06p2_' + arg + '.jpg', quality=94)
 else:
  w, f, a, b = map(int, sys.argv[1:])
  for n in range(a, b):
   sys.stdout.buffer.write(draw(n / f, w).tobytes())
