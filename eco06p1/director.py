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
model0 = bind('model', [I] + [F]*6)
load = bind('load_model', [ct.c_char_p], I)
proj = bind('project', [F]*3 + [ct.POINTER(F)])
tex0 = bind('screen_texture', [I, I, ct.c_void_p, I], I)
quad0 = bind('screen_quad', [I] + [F]*12)

models = {n: load(('models/' + n + '.bin').encode()) for n in ('truck',)}
assert min(models.values()) >= 0

N = 0x162d41; B = 0x285d9c; G = 0x267765; R = 0xc24d3b
W = 0xf8f3e8; W2 = 0xf0e7d6; GRID = 0xe3d8c3; INK = 0x3b4d5c; Y = 0xe5a93c; WOOD = 0xb57f50
DUR = 450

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
def mesh(n, x, y, z=0, s=1, yaw=0, clip=0): model0(models[n], x, y, z, s, yaw, clip)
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
 # Fixed-length analytical 2-bone IK: NEVER stretches beyond l1 + l2!
 v = sub(target, root)
 d = norm3(v)
 max_d = (l1 + l2) * 0.982
 min_d = abs(l1 - l2) + 0.04
 d_clamped = max(min_d, min(max_d, d))
 dir_v = unit3(v) if d > 1e-5 else (0.0, -1.0, 0.0)
 eff = add(root, scale3(dir_v, d_clamped))
 # Law of cosines for elbow offset along pole plane
 cos_a = max(-1.0, min(1.0, (l1*l1 + d_clamped*d_clamped - l2*l2) / (2.0 * l1 * d_clamped)))
 along = l1 * cos_a
 perp_len = sqrt(max(0.0, l1*l1 - along*along))
 # Orthogonalize pole_hint against dir_v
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

# Dedicated 16-character roster: (hair, skin, top, bottom, shoe, fem, glasses, jacket_col, mustache)
CAST = [
 (0x4f2c1b, 0xf4c599, 0xd94b34, 0x2c435c, 0x332c28, True,  False, None,     False), # 0: Maya (protagonist)
 (0x242026, 0xb87a52, 0x2c3f52, 0x2b333d, 0x1e2226, False, False, 0x455a6e, False), # 1: Studio photographer
 (0x382820, 0xe8b68a, 0x3d6e8c, 0x363d47, 0x2e2a26, False, False, None,     False), # 2: Warehouse packer
 (0x5e3c24, 0xd89f72, 0x4d7a5e, 0x3a404a, 0x2b2622, False, False, None,     False), # 3: Warehouse stock clerk
 (0x2c221d, 0xc2875e, 0x2a5485, 0x283342, 0x1f2124, False, False, 0x1e3f66, False), # 4: Delivery driver
 (0x6e4427, 0xf0be95, 0x6b5b8a, 0x313845, 0x2d2829, False, False, None,     False), # 5: Defaulting doorstep buyer
 (0x2b221e, 0xe6b488, 0xf0ede6, 0x263547, 0x24201e, False, False, 0x1e344d, False), # 6: Store manager (suit)
 (0x332824, 0xc78d64, 0xe8eef2, 0x2c3845, 0x232426, False, True,  0x2c4c6e, False), # 7: Lender analyst 1 (glasses)
 (0x1e191a, 0x9c6443, 0x36756d, 0x2e3540, 0x262426, True,  False, None,     False), # 8: Lender analyst 2 (female)
 (0x8a5832, 0xf2c8a2, 0x3b788c, 0x313e4f, 0x362b24, True,  False, None,     False), # 9: Furniture shopper (female)
 (0x2d2420, 0xe0ab80, 0xf2f0eb, 0x233447, 0x211e1c, False, False, 0x23527c, False), # 10: Furniture Store A salesman
 (0xb8bcc2, 0xf2c49b, 0x2f6b47, 0x5c3e26, 0x2e251e, False, True,  None,     True),  # 11: Furniture Store B salesman
 (0x241d1a, 0xd49b72, 0x3a6fa8, 0x2c3642, 0x242426, False, False, None,     False), # 12: Train loud caller
 (0x3c251c, 0x9e6746, 0xc98a38, 0x343e4a, 0x292624, True,  False, None,     False), # 13: Retail / train shopper
 (0x4c3526, 0xebb991, 0x5e7d5a, 0x353c47, 0x2b2926, False, False, None,     False), # 14: Researcher 1B / commuter
 (0x6e6a66, 0xe6b68c, 0x54687d, 0x2e3640, 0x262422, True,  True,  None,     False), # 15: Lead Researcher 1A (senior female)
]

def actor(x, y, role=0, yaw=0, seat=False, activity='idle', moment=0, hand_target=None, expr='neutral', left_target=None, headphones=False, bend=0.0, seat_z=0.48):
 # SINGLE RIGID CHARACTER RIG (Model X = Model X in standing, walking, sitting & close-ups).
 # Pelvis sits flush on seat_z when seated; knees bend smoothly on crouch (bend); returns (hand_L, hand_R) world coords!
 hair, skin, shirt, pants, shoe_col, fem, glasses, jcol, stache = CAST[role % len(CAST)]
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

 # Seamless pelvis flush with torso
 pb(o, yaw, (0, 0, base - .02), (tw * .96, td * .96, .16), pants, .028)

 # Unified torso
 pb(o, yaw, (0, shy * 0.5, base + th * .50), (tw, td, th), shirt, .036, torso_pitch)
 if jcol is not None:
  for sgn in [-1, 1]:
   pb(o, yaw, (sgn * tw * .31, shy * 0.5 - .01, base + th * .50), (tw * .40, td + .018, th + .01), jcol, .030, torso_pitch)
  pb(o, yaw, (0, shy * 0.5 - td/2 - .010, base + th * .54), (.052, .014, .25), R, .005, torso_pitch)
 elif fem:
  pb(o, yaw, (0, shy * 0.5 - td/2 - .002, shz - .045), (.14, .014, .065), skin, .008)

 # Neck
 pb(o, yaw, (0, shy, shz + .055), (.14, .14, .13), skin, .020)

 # Crisp thumbnail-proportioned head
 head_y = shy + (-.028 if activity == 'phone' else -.008)
 head = (0, head_y, zhead)
 head_ang = (.14 + .018 * sin(t * 1.1)) if activity == 'phone' else (.018 * sin(t * .8 + role) - bend * 0.12)
 if expr == 'hesitant' and activity == 'phone':
  head_ang = .06 + .015 * sin(t * 1.3)
 def htr(p):
  px, py, pz = p; dy = py - head_y; dz = pz - zhead
  return (px, head_y + dy*cos(head_ang) - dz*sin(head_ang), zhead + dy*sin(head_ang) + dz*cos(head_ang))
 def hb(p, d, k, r=.022, pitch=0):
  pb(o, yaw, htr(p), d, k, r, pitch + head_ang)

 hb(head, (.43, .38, .43), skin, .030)
 for sgn in [-1, 1]:
  hb((sgn * .22, head_y + .01, zhead - .02), (.050, .075, .11), skin, .016)

 # Sculpted hair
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

 # Optional over-ear noise-canceling headphones
 if headphones:
  hb((0, head_y + .01, zhead + .255), (.50, .07, .048), B, .016)
  for sgn in [-1, 1]:
   hb((sgn * .258, head_y + .01, zhead + .12), (.042, .062, .26), B, .014)
   hb((sgn * .268, head_y + .01, zhead - .02), (.085, .145, .175), N, .026)
   hb((sgn * .295, head_y + .01, zhead - .02), (.030, .105, .135), B, .018)

 # Expressive eyes with clean skin-toned eyelid drop (zero flat brown slits!)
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
  elif expr == 'annoyed':
   b_in = (ex - sgn * .042, head_y - .202, bz - .015)
   b_out = (ex + sgn * .046, head_y - .202, bz + .013)
  elif expr == 'surprised':
   b_in = (ex - sgn * .042, head_y - .202, bz + .026)
   b_out = (ex + sgn * .046, head_y - .202, bz + .020)
  elif expr == 'pleased':
   b_in = (ex - sgn * .042, head_y - .202, bz + .010)
   b_out = (ex + sgn * .046, head_y - .202, bz + .004)
  else:
   b_in = (ex - sgn * .042, head_y - .202, bz + .002)
   b_out = (ex + sgn * .046, head_y - .202, bz + .002)
  limb(tr(htr(b_in)), tr(htr(b_out)), .020, .018, hair, .005)

  if glasses:
   gx = ex; gy = head_y - .212; gz = zhead + .018
   hb((gx, gy, gz + .058), (.128, .015, .016), 0x1b1e22, .004)
   hb((gx, gy, gz - .058), (.128, .015, .016), 0x1b1e22, .004)
   hb((gx - .058, gy, gz), (.016, .015, .128), 0x1b1e22, .004)
   hb((gx + .058, gy, gz), (.016, .015, .128), 0x1b1e22, .004)
 if glasses:
  hb((0, head_y - .212, zhead + .026), (.065, .015, .015), 0x1b1e22, .004)

 hb((0, head_y - .198, zhead - .028), (.042, .030, .045), skin, .011)
 if stache:
  hb((0, head_y - .202, zhead - .068), (.155, .022, .036), hair, .007)

 mz = zhead - .102
 if expr in ('hesitant', 'worried'):
  hb((0, head_y - .196, mz), (.078, .016, .036), 0x5c231c, .009)
 elif expr == 'surprised':
  hb((0, head_y - .196, mz - .004), (.080, .016, .054), 0x4f1c17, .012)
 elif expr == 'pleased':
  hb((0, head_y - .196, mz), (.108, .015, .026), 0x5c2920, .007)
  hb((0, head_y - .200, mz + .004), (.078, .010, .011), 0xf8f4ec, .004)
 elif expr == 'talking':
  mh = .022 + .026 * abs(sin(t * 10.5 + role))
  hb((0, head_y - .196, mz), (.084, .016, mh), 0x541f1a, .007)
 elif expr == 'annoyed':
  hb((0, head_y - .196, mz - .004), (.090, .015, .017), 0x6e362c, .005)
 else:
  hb((0, head_y - .196, mz), (.084, .015, .018), 0x7a4236, .005)

 # Grounded legs with fixed thigh/shin lengths (identical thickness standing & sitting!)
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
   # Actor forward is -Y: lifted foot (cos > 0) MUST swing forward (d(dy)/dt < 0), planted foot pushes backward (+Y) -> ZERO moonwalking!
   dy = -.18 * sin(phase + sgn * pi/2) if activity == 'walk' else 0
   lift = .068 * max(0, cos(phase + sgn * pi/2)) if activity == 'walk' else 0
   foot = (lx, dy, .10 + lift)
   knee, foot = solve_ik_2bone(hip, foot, l_thigh, l_shin, (0, -1.0, 0.15))
  limb(tr(hip), tr(knee), lw_leg, lw_leg + .008, pants, .020)
  pb(o, yaw, knee, (lw_leg * .95, lw_leg * .95, lw_leg * .95), pants, .026)
  limb(tr(knee), tr(foot), lw_leg - .008, lw_leg, pants, .018)
  pb(o, yaw, (foot[0], foot[1] - .055, foot[2] - .038), (.16, .27, .12), shoe_col, .024)
  pb(o, yaw, (foot[0], foot[1] - .055, foot[2] - .088), (.17, .28, .030), 0xe6e2d8, .009)

 # RIGID 2-BONE IK ARMS with fixed lengths & solid joint caps (ZERO stretching, ZERO wooden bats!)
 sleeve_col = jcol if jcol else shirt
 arm_w = .118 if fem else .132
 l_upper = .245 if fem else .265
 l_fore  = .235 if fem else .255
 for sgn in [-1, 1]:
  shoulder = (sgn * (tw/2 + .052), shy * 0.6, shz - .065)
  pole = (sgn * 0.55, 0.35, -0.55)
  if activity == 'phone':
   # Hands cleanly grip the left & right edges of the raised phone with natural elbow bend!
   if sgn < 0:
    tgt = (-.092, -.405, base + .485)
   else:
    sway = .006 * sin(t * 2.0)
    tgt = (.096, -.405, base + .480 + sway)
   pole = (sgn * 0.55, 0.30, -0.80)
  elif hand_target and sgn > 0:
   tgt = hand_target
   # Keep elbow naturally outward on the right side (never slicing across torso!)
   pole = (0.75, 0.20, -0.55)
  elif left_target and sgn < 0:
   tgt = left_target
   pole = (-0.75, 0.20, -0.55)
  else:
   # Natural opposite arm swing synced to corrected leg phase
   dy = .16 * sin(phase + sgn * pi/2) if activity == 'walk' else -.025 * max(0, sin(t * 1.4 + role))
   tgt = (sgn * (tw/2 + .062), shy + dy, shz - .065 - (l_upper + l_fore) * 0.92)
   pole = (sgn * 0.25, 0.45, -0.25)

  elbow, end = solve_ik_2bone(shoulder, tgt, l_upper, l_fore, pole)
  # Solid shoulder cap + upper sleeve + elbow joint + forearm + solid hand
  pb(o, yaw, shoulder, (arm_w * 1.02, arm_w * 1.02, arm_w * 1.02), sleeve_col, .026)
  limb(tr(shoulder), tr(elbow), arm_w, arm_w + .006, sleeve_col, .018)
  pb(o, yaw, elbow, (arm_w * .88, arm_w * .88, arm_w * .88), sleeve_col if jcol else skin, .022)
  limb(tr(elbow), tr(end), arm_w * .84, arm_w * .86, jcol if jcol else skin, .016)
  pb(o, yaw, end, (.092, .088, .094), skin, .020)
  if sgn < 0: hand_L_w = tr(end)
  else: hand_R_w = tr(end)
 return hand_L_w, hand_R_w

def floor(w=10, d=8, k=0xcfa982):
 box(0, 0, -.10, w, d, .20, k)
 for i in range(-int(w/2), int(w/2) + 1):
  box(i, 0, .001, .016, d, .003, 0xb8936e)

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

def laptop(x, y, z, yaw=0):
 # Base sits under user's hands (+Y side = keyboard, -Y side = screen hinge facing user at +Y!)
 o = (x, y, z)
 pb(o, yaw, (0, 0, .012), (.38, .26, .020), 0x3b4856, .005)
 pb(o, yaw, (0, .025, .023), (.31, .14, .005), 0x222a33, .002)
 pb(o, yaw, (0, -.125, .105), (.38, .016, .18), 0x3b4856, .005, .20)
 pb(o, yaw, (0, -.114, .105), (.33, .006, .14), 0x9ac8e0, .002, .20)

def mug(x, y, z, k=0xf2ead9):
 cyl(x, y, z + .055, .045, .045, .11, k)

def chair(x, y, k=0x526b75):
 bevel(x, y, .43, .48, .44, .10, k, r=.024)
 bevel(x, y + .20, .80, .48, .09, .62, k, r=.028)
 for i in [-1, 1]:
  for j in [-1, 1]: box(x + i*.18, y + j*.15, .20, .055, .055, .40, 0x454f54)

def shoe(x, y, z, k=0xeae8e0, yaw=0, s=1):
 o = (x, y, z)
 pb(o, yaw, (0, 0, .027*s), (.18*s, .35*s, .055*s), 0xfbf9f2, .024*s)
 pb(o, yaw, (0, .045*s, .083*s), (.155*s, .25*s, .10*s), k, .04*s)
 pb(o, yaw, (0, -.10*s, .065*s), (.165*s, .13*s, .081*s), k, .032*s)
 pb(o, yaw, (0, .09*s, .128*s), (.13*s, .135*s, .085*s), k, .028*s)
 pb(o, yaw, (0, .095*s, .17*s), (.084*s, .072*s, .015*s), 0x2a3b4c, .007*s)
 for j in range(4): pb(o, yaw, (0, (-.055 + j*.032)*s, .137*s), (.103*s, .014*s, .015*s), 0xfbf9f0, .004*s)
 for i in [-1, 1]: pb(o, yaw, (i*.077*s, .015*s, .088*s), (.016*s, .15*s, .025*s), B, .007*s)

def carton(x, y, z, w=.40, d=.33, h=.22, k=0xc28f57):
 bevel(x, y, z + h/2, w, d, h, k, r=.012)
 box(x, y, z + h + .003, .065, d, .007, 0xe0ca9f)
 box(x + w*.23, y - d/2 - .002, z + h*.6, w*.27, .005, h*.35, 0xf6f3ea)
 for i in range(5): box(x + w*.14 + i*.012, y - d/2 - .006, z + h*.6, .004, .004, h*.22, N)

def folded_jacket(x, y, z, k=0xb5533c, s=1.0):
 bevel(x, y, z + .045*s, .34*s, .26*s, .09*s, k, r=.022*s)
 box(x, y, z + .092*s, .022*s, .25*s, .010*s, 0xebd39e)

def tree(x, y, s=1):
 cyl(x, y, .95*s, .16*s, .16*s, 1.9*s, 0x825a3c)
 for a, b, z, rx, k in [(0,0,2.2,1.15,0x357d3e),(-.5,.1,2.3,.78,0x4fa148),(.47,.12,2.55,.8,0x448f42),(0,-.26,2.93,.82,0x6eb854)]:
  ell(x + a*s, y + b*s, z*s, rx*s, rx*s, .92*rx*s, k)

def shelf(x, y, w=2.4, boxes=True):
 for p in [-1, 1]: box(x + p*w/2, y, 1.15, .06, .65, 2.3, 0x4b5863)
 for i in range(4):
  z = .20 + i*.64; box(x, y, z, w, .65, .065, 0x7e8b94)
  for j in range(4):
   if boxes: carton(x - w*.36 + j*w*.24, y, z + .035, w*.21, .52, .29)
   else: shoe(x - w*.36 + j*w*.24, y, z + .035, 0xebe7de if j%2 else 0x4a6680)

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

# Clean phone position cradled cleanly between Maya's 2-bone IK hands
screen_id = -1
PHONE = (.002, -.415, 1.135)

def compute_scroll_and_ui(state):
 # Returns (scroll_px, touch_xy_in_360x640_or_None, tap_strength_0_to_1)
 scroll = 0.0
 touch = None
 tap = 0.0
 if state == 'browse':
  scroll = 0.0
 elif state == 'color':
  if t < 11.15:
   p = q(10.24, 11.15); scroll = 78.0 * p
  else:
   scroll = 78.0
   tap = max(0.0, 1.0 - abs(t - 11.36) / 0.35)
   touch = (85, 377 - scroll) # Navy color swatch!
 elif state == 'size':
  if t < 12.35:
   p = q(11.76, 12.35); scroll = lerp(78.0, 155.0, p)
  else:
   scroll = 155.0
   tap = max(0.0, 1.0 - abs(t - 12.49) / 0.35)
   touch = (175, 455 - scroll) # Size 9!
 elif state == 'reviews':
  p = q(13.10, 15.20); scroll = lerp(155.0, 290.0, p)
 elif state == 'close':
  scroll = 290.0 if t < 30 else 0.0
  # Hovering directly over the little red X in the top-right corner!
  pulse = 0.5 + 0.5 * sin(t * 7.5)
  touch = (328, 25); tap = 0.45 + 0.55 * pulse
 elif state == 'offer':
  p = q(20.12, 21.15) if t < 100 else 1.0
  scroll = lerp(290.0, 365.0, p)
  if 25.7 <= t <= 26.52:
   tap = max(0.0, 1.0 - abs(t - 26.35) / 0.30)
   touch = (180, 808 - scroll) # BUY WITH PAY IN 4 button!
 elif state == 'jacket_offer':
  if 35.4 <= t <= 36.92 or t > 370:
   tap = max(0.0, 1.0 - abs(t - (36.1 if t < 100 else 373.0)) / 0.35)
   touch = (180, 534) # ADD TO BAG button!
 elif state == 'other':
  p = q(263.50, 268.20); scroll = 82.0 * p
 elif state == 'phones_offer':
  if t >= 293.08:
   tap = max(0.0, 1.0 - abs(t - 294.2) / 0.55)
   touch = (259, 503) # $35 upgrade badge!
 return scroll, touch, tap

def paint_screen(state, scroll=0.0, touch=None, tap=0.0):
 global c, screen_id
 old = globals().get('c')
 a = np.empty((640, 360), np.uint32)
 su = make_surface(a, 360, 640)
 c = C.Context(su); c.select_font_face('DejaVu Sans', 0, 1)
 rect(0, 0, 360, 640, 0xfdfbf7)

 def sneaker_vec(cx, cy, s=1.0, upper=0x344c6b):
  c.save(); c.translate(cx, cy); c.scale(s, s)
  c.set_source_rgb(*color(upper))
  c.move_to(-92, 14); c.curve_to(-92, -14, -58, -18, -34, -58); c.line_to(18, -42)
  c.curve_to(34, -10, 70, -10, 96, 2); c.line_to(96, 24); c.line_to(-92, 24); c.close_path(); c.fill()
  rrect(-96, 12, 194, 21, 9, 0xfdfbf7, 1, 0x9ea3a0, 1.5)
  for i in range(5): line(-30 + i*9, -34 + i*3, -2 + i*9, -25 + i*3, W, 3.8)
  line(-58, -3, 34, -2, Y, 8); c.restore()

 if state in ('browse', 'color', 'size', 'reviews', 'close', 'offer', 'shoe_paid', 'coupon', 'shipping', 'discount', 'jacket', 'jacket_offer', 'cart', 'paid'):
  c.save(); c.rectangle(0, 50, 360, 550); c.clip()
  if state in ('browse', 'color', 'size', 'reviews', 'close', 'offer', 'shoe_paid', 'coupon', 'shipping', 'discount'):
   sy = -scroll
   rrect(16, 64 + sy, 328, 178, 10, 0xebe8e1)
   shoe_col = 0x2a486e if (state in ('color', 'size', 'reviews', 'close', 'offer', 'shoe_paid') and (t >= 11.36 or t > 30)) else 0x8e9296
   sneaker_vec(180, 160 + sy, 1.0, shoe_col)
   text('Everyday Runner', 20, 266 + sy, 22, N, 320, 'left')
   if state == 'discount' and t >= 100.51:
    text('$80', 20, 302 + sy, 32, G, 100, 'left')
    text('$100', 102, 304 + sy, 20, INK, 80, 'left'); line(98, 304 + sy, 155, 304 + sy, R, 2.5)
   else:
    text('$100', 20, 302 + sy, 30, N, 120, 'left')

   text('COLOR', 20, 344 + sy, 13, INK, 120, 'left')
   for i, k in enumerate([0xd9d7cc, 0x2a486e, 0xc45a43]):
    sel = (i == (1 if (t >= 11.36 or state != 'browse') else 0))
    rrect(20 + i*48, 360 + sy, 34, 34, 17, k, 1, G if sel else 0xc4bfb6, 3 if sel else 1.5)

   text('SIZE', 20, 418 + sy, 13, INK, 120, 'left')
   for i, n in enumerate([7, 8, 9, 10, 11]):
    sel = (n == 9 and (t >= 12.49 or state in ('reviews', 'close', 'offer', 'shoe_paid')))
    rrect(20 + i*64, 434 + sy, 54, 42, 7, 0xe4eee8 if sel else 0xf2eee6, 1, G if sel else GRID, 2.5 if sel else 1.5)
    text(n, 47 + i*64, 455 + sy, 18, G if sel else N)

   rrect(16, 496 + sy, 328, 124, 9, 0xedf0eb, 1, GRID, 1.5)
   text('★★★★☆  Customer Reviews', 28, 518 + sy, 15, N, 300, 'left')
   text('Alex: Definitely runs small!', 28, 548 + sy, 14, R, 304, 'left')
   text('Sam: No way — true to size.', 28, 574 + sy, 14, B, 304, 'left')
   text('Alex: Size up or regret it.', 28, 598 + sy, 13, INK, 304, 'left')

   rrect(16, 636 + sy, 328, 126, 10, 0xe2f0e8, 1, G, 2.5)
   text('4 interest-free payments' if (t >= 21.15 or t > 30) else 'Pay over time', 30, 662 + sy, 16, N, 290, 'left')
   if t >= 22.59 or t > 30:
    text('$25', 30, 704 + sy, 38, G, 130, 'left')
   if t >= 23.68 or t > 30:
    text('First due today', 326, 700 + sy, 14, INK, 160, 'right')
   if t >= 25.32 or t > 30:
    text('0% APR • No interest', 30, 738 + sy, 14, G, 290, 'left')
   btn_col = darken(G, 0.85) if (state == 'offer' and tap > 0.3) else G
   rrect(20, 780 + sy, 320, 56, 9, btn_col); text('BUY WITH PAY IN 4', 180, 808 + sy, 18, W)

   if state == 'shoe_paid':
    rrect(16, 330, 328, 240, 12, 0xffffff, 0.98, G, 2.5)
    text('Order Placed!', 180, 390, 28, G)
    text('$25 paid today', 180, 440, 26, N)
    rrect(36, 492, 288, 52, 8, N); text('CONTINUE SHOPPING', 180, 518, 16, W)
   elif state in ('shipping', 'coupon', 'discount'):
    rrect(16, 350, 328, 110, 10, 0xe2f0e8, 1, G, 2.5)
    lbl = {'shipping': 'FREE SHIPPING APPLIED', 'coupon': 'PROMO CODE: SAVE10', 'discount': 'WEEKEND SALE: −$20'}[state]
    text(lbl, 180, 405, 20, G, 300)
  elif state in ('jacket', 'jacket_offer'):
   rrect(16, 66, 328, 238, 10, 0xeee8dc)
   c.set_source_rgb(*color(0xb5533c))
   c.move_to(133, 92); c.line_to(93, 122); c.line_to(68, 252); c.line_to(115, 262); c.line_to(126, 214)
   c.line_to(126, 278); c.line_to(234, 278); c.line_to(234, 214); c.line_to(245, 262); c.line_to(292, 252)
   c.line_to(267, 122); c.line_to(227, 92); c.close_path(); c.fill()
   line(180, 106, 180, 276, 0xebd39e, 4)
   text('Canvas Work Jacket', 20, 330, 22, N, 320, 'left')
   if t >= 33.71 or state == 'jacket_offer':
    text('$80', 20, 372, 32, N, 120, 'left')
   if state == 'jacket_offer' and (t >= 34.90 or t > 100):
    rrect(16, 406, 328, 76, 10, 0xe2f0e8, 1, G, 2.5)
    text('4 payments of $20', 180, 434, 22, G)
    text('+$20 to today’s payment', 180, 463, 15, INK)
   rrect(20, 506, 320, 56, 9, G if state == 'jacket_offer' else N)
   text('ADD TO BAG', 180, 534, 19, W)
  elif state in ('cart', 'paid'):
   text('ORDER SUMMARY', 20, 88, 22, N, 320, 'left')
   for i, (nm, val) in enumerate([('Everyday Runner', '$100'), ('Canvas Jacket', '$80')]):
    rrect(16, 124 + i*82, 328, 66, 9, 0xefeae0)
    text(nm, 28, 157 + i*82, 17, N, 200, 'left'); text(val, 330, 157 + i*82, 21, N, 100, 'right')
   text('Order total', 20, 324, 18, INK, 180, 'left'); text('$180', 332, 324, 30, R, 120, 'right')
   line(20, 362, 340, 362, GRID, 2)
   text('Paid today', 20, 402, 20, N, 180, 'left'); text('$45', 332, 402, 34, G, 120, 'right')
   rrect(24, 468, 312, 54, 9, 0xe2f0e8, 1, G, 2); text('Payment confirmed', 180, 495, 20, G)
  c.restore()
  rect(0, 0, 360, 50, N); text('THREAD & SOLE', 16, 26, 17, W, 240, 'left')
  if state == 'close': rrect(310, 8, 36, 34, 8, R)
  text('×', 328, 25, 24, W)

 elif state == 'ad':
  rect(0, 0, 360, 50, 0x1e242b); text('VIDSTREAM', 16, 26, 17, W, 200, 'left'); text('HD', 324, 26, 14, R)
  rrect(12, 62, 336, 215, 8, 0xc7b39b)
  rect(26, 198, 308, 66, 0x8f623e)
  for i in range(4):
   rect(26 + i*78, 82, 70, 96, 0xebe0cd); rect(82 + i*78, 124, 6, 18, N)
  rect(12, 265, 336, 12, 0x1e242b, 0.8); rect(12, 265, 190, 12, R)
  text('Restoring a 1970s Kitchen', 18, 306, 18, N, 324, 'left')
  text('412K views • 2 days ago', 18, 332, 13, INK, 240, 'left')
  rrect(14, 366, 332, 198, 10, 0xffffff, 1, B, 2)
  rrect(24, 376, 92, 24, 6, 0xe4eef7); text('SPONSORED', 70, 388, 11, B)
  sneaker_vec(102, 470, 0.65, 0x2a486e)
  text('Everyday Runner', 182, 438, 17, N, 152, 'left')
  text('$100 • Free returns', 182, 466, 13, INK, 152, 'left')
  rrect(182, 492, 144, 42, 8, B); text('SHOP NOW', 254, 513, 15, W)

 elif state == 'other':
  rect(0, 0, 360, 50, 0x224c6b); text('EVERYDAY CART', 16, 26, 17, W, 240, 'left')
  c.save(); c.rectangle(0, 50, 360, 550); c.clip()
  items = [('Denim Jeans', '$68', '4 × $17', B), ('Facial Moisturizer', '$44', '4 × $11', 0xc47b72), ('Weekly Groceries', '$96', '4 × $24', G)]
  for i, (nm, pr, p4, col) in enumerate(items):
   yy = 70 + i*175 - scroll
   rrect(16, yy, 328, 154, 10, 0xf2eee6, 1, GRID, 1.5)
   rrect(30, yy + 22, 88, 110, 9, col)
   text(nm, 136, yy + 48, 18, N, 195, 'left')
   text(pr, 136, yy + 82, 22, N, 120, 'left')
   rrect(136, yy + 102, 168, 34, 7, 0xe2f0e8, 1, G, 1.5)
   text('Pay in 4: ' + p4, 220, yy + 119, 14, G, 156)
  c.restore()

 elif state in ('phones', 'phones_offer'):
  rect(0, 0, 360, 50, 0x1e2c3d); text('AUDIOHUB', 16, 26, 18, W, 200, 'left')
  for i, (nm, pr, inst, subl) in enumerate([('Studio Basic', '$80', '$20', 'Standard fit'), ('Studio NC', '$140', '$35', 'Active Noise Canceling')]):
   y = 60 + i*226
   rrect(16, y, 328, 212, 10, 0xf0eee8, 1, G if (i == 1 and state == 'phones_offer' and t >= 293.08) else GRID, 2.5 if (i == 1 and state == 'phones_offer' and t >= 293.08) else 1.5)
   c.set_source_rgb(*color(N if i == 0 else B)); c.set_line_width(12); c.arc(180, y + 66, 38, pi, 2*pi); c.stroke()
   for j in [-1, 1]: rrect(180 + j*36 - 14, y + 54, 28, 48, 11, N if i == 0 else B)
   text(nm, 26, y + 128, 19, N, 240, 'left')
   text(subl, 26, y + 150, 13, INK, 240, 'left')
   if (i == 0 and t >= 276.27) or (i == 1 and t >= 280.28) or state == 'phones_offer':
    text(pr, 26, y + 184, 28, N, 120, 'left')
   if state == 'phones_offer' and t >= (291.16 if i == 0 else 293.08):
    rrect(186, y + 164, 146, 36, 8, 0xe2f0e8, 1, G, 1.5)
    text('4 × ' + inst, 259, y + 182, 19, G, 134)
  if state == 'phones_offer' and t >= 297.95:
   rrect(58, 514, 244, 34, 8, G); text('Only +$15 per payment', 180, 531, 16, W, 228)

 elif state in ('bank', 'payday'):
  rect(0, 0, 360, 54, G); text('FIRST METRO BANK', 16, 28, 16, W, 250, 'left')
  rrect(16, 70, 328, 128, 10, 0xffffff, 1, GRID, 1.5)
  text('CHECKING ••4821', 30, 96, 14, INK, 280, 'left')
  text('Available balance', 30, 124, 15, INK, 280, 'left')
  text('$1,805.00' if state == 'payday' else '$55.00', 30, 164, 34, G, 290, 'left')
  text('RECENT ACTIVITY', 20, 228, 13, INK, 280, 'left')
  rows = [('Paycheck Deposit', '+$1,850.00', G), ('Thread & Sole (1/4)', '−$25.00', R), ('Thread & Sole (1/4)', '−$20.00', R)] if state == 'payday' else [('Thread & Sole (1/4)', '−$25.00', R), ('Thread & Sole (1/4)', '−$20.00', R)]
  for i, (nm, val, col) in enumerate(rows):
   rrect(16, 246 + i*74, 328, 60, 8, 0xf2f0ea)
   text(nm, 28, 276 + i*74, 14, N, 195, 'left')
   text(val, 330, 276 + i*74, 16, col, 115, 'right')

 # Crisp, non-obstructive touch ripple right on the exact spoken UI target!
 if touch is not None and tap > 0.05:
  tx, ty = touch
  ring_col = R if state == 'close' else G
  rad = 14 + 14 * (1.0 - tap)
  c.save()
  c.set_source_rgba(*color(ring_col), 0.25 * tap)
  c.arc(tx, ty, rad, 0, 2*pi); c.fill()
  c.set_source_rgba(*color(ring_col), 0.85 * tap); c.set_line_width(3.0)
  c.arc(tx, ty, rad, 0, 2*pi); c.stroke()
  c.set_source_rgba(*color(ring_col), 0.90 * tap)
  c.arc(tx, ty, 5.0, 0, 2*pi); c.fill()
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

def shopstate():
 if t < 10.24: return 'browse'
 if t < 11.76: return 'color'
 if t < 13.10: return 'size'
 if t < 18.06: return 'reviews'
 if t < 20.12: return 'close'
 if t < 26.52: return 'offer'
 if t < 31.08: return 'shoe_paid'
 if t < 34.44: return 'jacket'
 if t < 36.92: return 'jacket_offer'
 return 'cart'

def maya_expr(state):
 if state == 'close': return 'hesitant'
 if state == 'offer': return 'surprised' if t < 23.68 else 'pleased'
 if state in ('shoe_paid', 'jacket_offer', 'cart', 'payday'): return 'pleased'
 return 'neutral'

def aptshot(a, b, state, angle='wide'):
 u = q(a, b)
 scroll, touch, tap = compute_scroll_and_ui(state)
 if angle == 'wide':
  cam(mix((3.7, -5.5, 2.75), (2.7, -5.4, 2.45), u), (0, -.03, .96), 3.65, True)
  apt()
  actor(0, 0, 0, seat=True, seat_z=0.56, activity='phone', expr=maya_expr(state))
  phone(state, scroll, touch, tap)
 elif angle == 'face':
  # Clean 3/4 face close-up — solid Model X arms cradling phone cleanly!
  cam(mix((1.55, -3.15, 1.72), (1.15, -2.90, 1.66), u), (0, -.08, 1.08), 1.52, True)
  apt()
  actor(0, 0, 0, seat=True, seat_z=0.56, activity='phone', expr=maya_expr(state))
  phone(state, scroll, touch, tap)
 elif angle == 'screen':
  # Clean, 100% unobstructed angled phone POV over warm living room backdrop (ZERO floating thumb-log!)
  sway_x = .012 * sin((t - a) * 1.4)
  sway_y = .008 * cos((t - a) * 1.1)
  pov_pos = (.005, -.38, 1.38)
  cam(mix((.04 + sway_x, .22 + sway_y, 3.85), (.11 + sway_x, .26 + sway_y, 3.74), u), pov_pos, .43, True)
  apt()
  phone(state, scroll, touch, tap, s=1.08, pos=pov_pos, pitch=.72)
 else:
  cam(mix((2.8, -2.2, 2.85), (2.4, -2.3, 2.70), u), (0, -.18, 1.0), 2.4, True)
  apt()
  actor(0, 0, 0, seat=True, seat_z=0.56, activity='phone', expr=maya_expr(state))
  phone(state, scroll, touch, tap)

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

def photo_studio(a, b):
 u = q(a, b)
 cam(mix((3.2, -4.8, 2.55), (2.2, -4.1, 2.25), u), (0, .1, 1.15), 3.6, True)
 floor(8, 6, 0xd4d2cc); box(0, 2.9, 1.6, 8, .12, 3.2, 0xf2f0eb)
 counter(0, .25, .86, 1.5, 1.0, 0xf5f3ee)
 cyl(0, .25, .93, .42, .42, .05, 0xdfe3e6)
 shoe(0, .25, .96, 0x2a486e, yaw=.25 + u*2*pi, s=1.65)
 flash = 1.0 if ((t - a) % 1.05) < 0.14 else 0.0
 lb_col = 0xffffff if flash > 0 else 0xf2ead6
 for sx in [-1.25, 1.25]:
  cyl(sx, .20, .75, .035, .035, 1.50, N)
  bevel(sx, .20, 1.58, .50, .18, .45, lb_col, yaw=-sx*.35, pitch=.14, r=.025)
 cyl(-.45, -1.05, .66, .03, .03, 1.32, 0x2d353d)
 for leg_a in [0, 2.1, 4.2]:
  limb((-.45, -1.05, .65), (-.45 + .35*cos(leg_a), -1.05 + .35*sin(leg_a), .02), .03, .03, 0x2d353d, .008)
 bevel(-.45, -1.05, 1.38, .26, .18, .18, N, r=.025)
 cyl(-.45, -.90, 1.38, .068, .068, .15, 0x1b2229, 1)
 actor(-.45, -1.46, 1, face_toward((-.45, -1.46), (-.45, .25)), hand_target=(.14, -.36, 1.34), left_target=(-.14, -.36, 1.34), expr='focused')

def warehouse_stock(a, b):
 u = q(a, b)
 cam(mix((5.5, -7.8, 4.0), (4.2, -7.2, 3.3), u), (0, .2, 1.15), 6.6, True)
 floor(13, 10, 0xbec2bf); box(0, 4.9, 2.1, 13, .16, 4.2, 0xd4dad8)
 for sx in [-4.0, 0, 4.0]: shelf(sx, 3.4, 2.8, True)
 counter(.3, -.3, .90, 2.5, 1.0, 0xb58656)
 carton(-.55, -.30, .95, .44, .32, .22)
 carton(.55, -.30, .95, .44, .32, .22)
 carton(0.0, -.02, .95, .44, .32, .22)
 wx = lerp(-2.6, 2.0, u)
 dist_w = abs(wx - (-2.6))
 actor(wx, 2.05, 3, face_toward((-2.6, 2.05), (2.0, 2.05)), activity='walk', moment=dist_w / 0.72, expr='neutral')
 actor(0.0, .38, 2, 0, hand_target=(.22, -.38, 1.15 + .018*sin(t*3.5)), left_target=(-.22, -.38, 1.15), expr='neutral')

def pack_detail(a, b, with_jacket=False):
 # Packer stands cleanly behind box; flaps fold OUTWARD; high arc clears rim (ZERO flap clipping, ZERO rubber arm!)
 u = q(a, b)
 if with_jacket:
  cam(mix((-1.85, -3.20, 2.75), (-1.25, -2.90, 2.50), u), (-.05, -.05, 1.10), 2.65, True)
 elif a > 300:
  cam(mix((2.40, -3.10, 2.70), (1.85, -2.85, 2.45), u), (-.05, -.05, 1.10), 2.60, True)
 else:
  cam(mix((2.10, -3.35, 2.88), (1.55, -3.05, 2.60), u), (-.05, -.05, 1.10), 2.72, True)
 floor(8, 6, 0xc2c6c4); box(0, 2.9, 1.55, 8, .12, 3.1, 0xdce0da)
 shelf(-2.5, 2.4, 2.4, True); shelf(1.2, 2.4, 2.4, True)
 counter(0, 0, .89, 2.3, .84, 0xb88656)
 bx = -.02; by = .12; z = .945
 box(bx, by, z + .025, .70, .44, .05, 0xc28f57)
 for i in [-1, 1]:
  box(bx + i*.33, by, z + .13, .040, .44, .21, 0xc28f57)
  box(bx, by + i*.20, z + .13, .70, .040, .21, 0xc28f57)
 box(bx - .44, by, z + .21, .20, .44, .026, 0xcca170, pitch=0)
 box(bx + .44, by, z + .21, .20, .44, .026, 0xcca170, pitch=0)
 shoe(bx - .14, by, z + .055, 0x2a486e, s=.90)
 p = q(a + .30, b - .55)
 px_tgt = lerp(.40, bx + .12, p)
 arc_z = z + .065 + .30 * sin(pi * p)
 _, hR = actor(.18, .58, 2, 0, hand_target=(px_tgt - .18, by - .58, arc_z + .10), left_target=(-.22, -.32, z + .22), expr='neutral')
 item_z = max(z + .055, hR[2] - .10)
 if with_jacket:
  shoe(bx + .12, by - .04, z + .055, 0x2a486e, s=.90)
  folded_jacket(hR[0], hR[1], item_z, 0xb5533c, 0.90)
 else:
  shoe(hR[0], hR[1], item_z, 0x2a486e, s=.90)
 carton(.78, .14, z, .36, .28, .20)

def retail_checkout(a, b):
 # Manager arms stay cleanly in front of his sides with 2-bone IK (ZERO plank across tie, ZERO monitor clipping!)
 u = q(a, b)
 if a < 90:
  cam(mix((3.25, -4.25, 2.72), (2.55, -3.85, 2.40), u), (0, 0, 1.05), 3.60, True)
 elif a < 150:
  cam(mix((2.40, -4.35, 2.45), (3.10, -4.05, 2.65), u), (-.05, 0, 1.05), 3.45, True)
 elif a < 300:
  cam(mix((-2.60, -4.15, 2.55), (-1.95, -3.80, 2.35), u), (0, 0, 1.06), 3.50, True)
 else:
  cam(mix((2.85, -3.95, 2.50), (2.25, -3.65, 2.30), u), (0, 0, 1.06), 3.35, True)
 floor(8, 7, 0xd4c7b0); box(0, 3.4, 1.6, 8, .15, 3.2, 0xf2eadb)
 shelf(-2.4, 2.7, 2.0, False); shelf(1.3, 2.7, 2.0, False)
 bevel(0, 0, .52, 2.4, 1.0, 1.04, 0x8f6b4a, r=.03)
 bevel(0, 0, 1.08, 2.5, 1.08, .10, 0xe0c8a4, r=.018)
 bevel(.92, .18, 1.32, .44, .06, .34, N, r=.016); box(.92, .18, 1.12, .26, .22, .05, N)
 box(.92, .14, 1.32, .36, .01, .26, 0x88c4b8)
 shoe(-.22, -.08, 1.14, 0x2a486e, s=1.25)
 # Manager right hand gestures naturally on his right side, left hand lightly on counter
 actor(.15, .84, 6, 0, hand_target=(.24, -.36, 1.22 + .028*sin(t*3.2)), left_target=(-.22, -.34, 1.16), expr='pleased')
 actor(-.68, -1.14, 13, face_toward((-.68, -1.14), (-.15, .05)), expr='neutral')

def doorstep(a, b):
 # Clear front concrete walkway from sidewalk to porch mat!
 # Driver walks UP walkway -> bends to place box flush on mat at 184.98s -> turns 180° -> walks DOWN clear walkway!
 u = q(a, b)
 cam(mix((4.2, -6.2, 2.8), (3.1, -5.5, 2.45), u), (0, .1, 1.0), 4.6, False)
 box(0, -3.5, -.16, 14, 4.5, .20, 0x5c636b)
 box(0, -1.0, -.10, 14, 1.2, .12, 0xcac6bc)
 box(0, 1.5, -.12, 14, 4.5, .16, 0x6ba655)
 # Front concrete walkway connecting sidewalk to porch!
 box(0, -.05, -.055, 1.35, 1.6, .09, 0xd4cbbd)
 box(0, .95, -.05, 3.6, 1.5, .10, 0xd4cbbd)
 box(0, 2.15, 1.65, 6.2, .20, 3.3, 0xe8d5bc)
 bevel(0, 2.02, 1.15, 1.10, .14, 2.25, 0x3a5c78, r=.03)
 box(.38, 1.90, 1.08, .08, .05, .10, Y)
 window(1.9, 2.02, 1.90, 1.30, 1.20)
 # Bush moved completely clear of walkway to far porch corner!
 plant(-1.85, 1.55); tree(-3.8, 1.2, 0.9)
 mesh('truck', -3.2, -3.1, -.05, .52, -pi/2)
 bevel(0, 1.05, .015, 1.1, .56, .03, 0x8a6b4e, r=.01)

 if t < 184.10:
  p1 = q(a, 184.10)
  dy = lerp(-.95, .52, p1)
  dist1 = abs(dy - (-.95))
  dyaw = face_toward((0.0, -.95), (0.0, .52))
  hL, hR = actor(0.0, dy, 4, dyaw, activity='walk', moment=dist1 / 0.72,
                 hand_target=(.22, -.38, .96), left_target=(-.22, -.38, .96), expr='neutral')
  cx, cy, cz = mix(hL, hR, 0.5)
  carton(cx, cy + .04, cz - .11, .42, .30, .22)
 elif t < 185.05:
  p2 = q(184.10, 185.00)
  dy = .52; dyaw = pi
  hL, hR = actor(0.0, dy, 4, dyaw, activity='idle', bend=p2,
                 hand_target=(.22, -.40, lerp(.96, .16, p2)),
                 left_target=(-.22, -.40, lerp(.96, .16, p2)), expr='neutral')
  cx, cy, cz = mix(hL, hR, 0.5)
  carton(cx, cy + .04, max(.032, cz - .11), .42, .30, .22)
 elif t < 185.85:
  u_stand = q(185.05, 185.45)
  u_turn = q(185.45, 185.85)
  dyaw = lerp(pi, 0.0, u_turn)
  actor(0.0, .52, 4, dyaw, activity='idle', bend=1.0 - u_stand, expr='neutral')
  carton(0.0, .96, .032, .42, .30, .22)
 else:
  p4 = q(185.85, b)
  dy = lerp(.52, -.95, p4)
  dist4 = abs(dy - .52)
  dyaw = face_toward((0.0, .52), (0.0, -.95))
  actor(0.0, dy, 4, dyaw, activity='walk', moment=dist4 / 0.72, expr='neutral')
  carton(0.0, .96, .032, .42, .30, .22)

 actor(.95, 1.38, 5, face_toward((.95, 1.38), (0.0, 1.02)), expr='pleased' if t >= 184.98 else 'neutral')

def office_finance(a, b, mode='finance'):
 # Monitors moved to outer desk sides so faces are 100% UNOBSTRUCTED; forearms rest ON TOP of desk!
 u = q(a, b)
 cam(mix((3.3, -4.7, 2.90), (2.3, -4.2, 2.65), u), (0, .08, 1.12), 4.1, True)
 floor(9, 8, 0xc7d1d4); box(0, 3.9, 1.6, 9, .12, 3.2, 0xe5edf0)
 for sx in [-2.4, 2.4]: window(sx, 3.80, 1.85, 2.4, 1.40)
 for sx, side in [(-1.15, -1), (1.15, 1)]:
  counter(sx, 0, .86, 1.85, .88, 0xc4ccca)
  laptop(sx, .24, .91, 0)
  mug(sx + side * .52, .12, .91, 0xf2ead9 if side < 0 else 0x3b6e8c)
  box(sx - side * .46, .04, .918, .24, .30, .010, W, .08)
 chair(-1.15, .63); chair(1.15, .63)
 actor(-1.15, .63, 7, 0, seat=True, seat_z=0.48, hand_target=(.11, -.36, .955 + .009*sin(t*13)), left_target=(-.11, -.36, .955 + .009*cos(t*11)), expr='focused')
 actor(1.15, .63, 8, 0, seat=True, seat_z=0.48, hand_target=(.11, -.36, .955 + .009*sin(t*12)), left_target=(-.11, -.36, .955 + .009*cos(t*10)), expr='neutral')
 if mode == 'check':
  actor(0.0, 1.42, 6, 0, hand_target=(.24, -.34, 1.24 + .025*sin(t*3)), expr='talking')

def showroom_a(a, b, offer=False):
 # Dynamic 3/4 two-shot showing BOTH shopper's expression & salesman (zero back-to-camera static hold!)
 u = q(a, b)
 if a > 248:
  cam(mix((2.4, -5.2, 2.55), (3.6, -5.4, 2.75), u), (-.15, .25, 1.05), 4.6, True)
 else:
  cam(mix((4.4, -5.8, 2.85), (3.1, -5.2, 2.55), u), (-.15, .25, 1.05), 4.8, True)
 floor(12, 9, 0xd4b28a)
 box(0, 4.4, 1.65, 12, .16, 3.3, 0xf5ece0)
 for i in range(-8, 9): box(-1.4 + i*.22, 4.28, 1.65, .09, .06, 3.1, 0xb88656)
 window(3.4, 4.28, 2.0, 2.2, 1.45)
 plant(3.2, 2.8)
 couch(-1.3, 1.25, 0x2f7572, 0x4ea19b, 0xf0be5c)
 couch(2.4, 2.55, 0x466d85, 0x678fa8, 0xe8d9b8)
 box(-2.55, -.05, .52, .34, .18, 1.04, W)
 sign3d(-2.55, -.15, .80, .38, .44, '$1,200' if t >= 237.95 else 'SOFA', '0% APR' if (offer and t >= 245.69) else '', W, N, G)
 # Shopper angled 3/4 toward salesman & sofa so her face & reaction are visible!
 actor(-.85, -.55, 9, face_toward((-.85, -.55), (.65, -.35)),
       hand_target=(.18, -.32, 1.10 + .02*sin(t*2.4)) if offer else None,
       expr='pleased' if offer else 'neutral')
 # Salesman gestures naturally with animated arm sway (zero zombie freeze!)
 gest = .045 * sin((t - a) * 2.8)
 actor(.85, -.25, 10, face_toward((.85, -.25), (-.85, -.55)),
       hand_target=(.22, -.34, 1.14 + gest), expr='talking' if offer else 'pleased')

def showroom_b(a, b):
 # Salesman & brochure completely clear of the caramel couch armrest! 3/4 two-shot!
 u = q(a, b)
 cam(mix((-4.2, -5.6, 2.80), (-3.1, -5.1, 2.52), u), (.15, .25, 1.05), 4.7, True)
 floor(12, 9, 0xb8bec2)
 box(0, 4.4, 1.65, 12, .16, 3.3, 0xd9e1e6)
 for sx in [-3.4, 0.2, 3.6]:
  bevel(sx, 4.26, 1.85, 1.8, .08, 1.6, 0xa86452, r=.02)
 plant(-3.1, 2.6)
 couch(1.45, 1.35, 0xb87846, 0xd19462, 0xf2e8d5)
 box(2.65, -.05, .52, .34, .18, 1.04, W)
 sign3d(2.65, -.15, .80, .38, .44, '$1,200', 'CASH / CARD', W, N, INK)
 # Both characters cleanly in foreground clear of the couch!
 actor(.75, -.55, 9, face_toward((.75, -.55), (-.75, -.45)), expr='hesitant')
 gest = .035 * sin((t - a) * 2.5)
 syaw = face_toward((-.75, -.45), (.75, -.55))
 _, hR = actor(-.75, -.45, 11, syaw, hand_target=(.22, -.36, 1.12 + gest), expr='talking')
 if t >= 247.50:
  bevel(hR[0], hR[1], hR[2] + .04, .22, .025, .28, 0xf7f1e1, yaw=syaw + .2, r=.005)
  bevel(hR[0] + .05, hR[1] - .03, hR[2] - .02, .13, .025, .13, 0xb87846, yaw=syaw + .2, r=.005)

def train_scene(a, b, calm=False):
 # CRITICAL: cam() MUST run FIRST before floor/walls/seats/windows so tris aren't cleared!
 u = q(a, b)
 if calm:
  cam(mix((.85, -2.55, 1.62), (.45, -2.25, 1.56), u), (-.10, 1.42, 1.18), 1.65, True)
 else:
  cam(mix((2.6, -4.6, 2.25), (1.8, -4.1, 2.08), u), (.15, 1.15, 1.15), 3.65, True)

 floor(8, 5.5, 0xa8aeb2)
 box(0, 2.55, 1.50, 8, .12, 3.0, 0xd6dfe6)
 for j in [-2.2, 0, 2.2]:
  window(j, 2.46, 1.85, 1.75, .92, 0x7bc0eb)
 for i in range(6):
  bx = -3.4 + ((i*1.5 + (t - a)*2.6) % 7.2)
  box(bx, 2.41, 1.75, .42, .012, .65, [0x6e8599, 0x5c9956, 0x8ea4b5][i % 3])
 for i in range(5):
  sx = -2.6 + i*1.3
  bevel(sx, 1.55, .46, 1.16, .82, .18, 0x2c5d82, r=.035)
  bevel(sx, 1.90, .86, 1.16, .18, .76, 0x2c5d82, r=.035)
 for sx in [-3.4, 3.4]: cyl(sx, .25, 1.45, .035, .035, 2.9, 0x8c969e)

 if calm:
  actor(-.10, 1.48, 0, 0, seat=True, seat_z=0.55, expr='pleased', headphones=True)
  cy_c = face_toward((1.85, 1.48), (1.3, 0.2))
  _, hR = actor(1.85, 1.48, 12, cy_c, seat=True, seat_z=0.55, hand_target=(.24, -.10, 1.38), expr='talking')
  bevel(hR[0], hR[1], hR[2] + .02, .07, .025, .14, N, cy_c, 0, .01)
 else:
  actor(-1.3, 1.48, 0, 0, seat=True, seat_z=0.55, expr='annoyed')
  actor(-2.6, 1.48, 13, 0, seat=True, seat_z=0.55, expr='annoyed')
  actor(2.6, 1.48, 14, 0, seat=True, seat_z=0.55, expr='neutral')
  cyaw = face_toward((1.15, .55), (.2, -1.2))
  _, hR = actor(1.15, .55, 12, cyaw, activity='idle',
                hand_target=(.25, -.08, 1.56), left_target=(-.26, -.36, 1.18 + .05*sin(t*4.5)), expr='talking')
  bevel(hR[0], hR[1], hR[2] + .02, .075, .026, .15, N, cyaw, 0, .01)

def research_room(a, b, team=1):
 # Faces 100% unobstructed, desks fully furnished with laptops/papers/mugs, RETAIL DATA sign cleanly framed!
 u = q(a, b)
 if team == 1:
  cam(mix((2.6, -4.0, 2.95), (1.7, -3.6, 2.65), u), (0, .18, 1.12), 3.9, True)
  floor(8, 7, 0xd4c2a8); box(0, 3.4, 1.5, 8, .13, 3, 0xebe6db)
  window(-1.9, 3.3, 1.9, 2.3, 1.35); window(1.9, 3.3, 1.9, 2.3, 1.35)
  counter(0, 0, .86, 2.8, .96, 0xb88b5a)
  laptop(-.62, .29, .91, 0); laptop(.62, .29, .91, 0)
  for px, py in [(-.14, .08), (.16, -.06)]:
   box(px, py, .92, .24, .32, .012, W, .06)
  mug(-1.05, .14, .91, 0xe8dec8); mug(1.05, .14, .91, 0x3b6e8c)
  chair(-.62, .68); chair(.62, .68)
  actor(-.62, .68, 15, 0, seat=True, seat_z=0.48, hand_target=(.11, -.36, .955 + .009*sin(t*12)), left_target=(-.11, -.36, .955 + .009*cos(t*11)), expr='talking')
  actor(.62, .68, 14, 0, seat=True, seat_z=0.48, hand_target=(.11, -.36, .955 + .009*sin(t*13)), left_target=(-.11, -.36, .955 + .009*cos(t*10)), expr='focused')
 else:
  cam(mix((-1.35, -5.0, 2.48), (-.75, -4.7, 2.32), u), (0, .75, 1.38), 5.35, True)
  floor(8, 7, 0xbec9cf); box(0, 2.75, 1.5, 8, .13, 3, 0xdce6ed)
  bevel(0, 2.62, 1.82, 2.45, .08, 1.05, N, r=.02)
  sign3d(0, 2.57, 1.82, 2.30, .92, 'RETAIL DATA', 'TRANSACTION LOGS', 0xf8f3e8, N, B)
  counter(0, .06, .86, 2.8, .94, 0xc7ced1)
  laptop(-.66, .33, .91, 0); laptop(.66, .33, .91, 0)
  for px, py in [(-.14, .06), (.16, -.04)]:
   box(px, py, .92, .24, .32, .014, W, -.05)
  mug(-1.08, .16, .91, 0xf2ead9); mug(1.08, .16, .91, 0xd96b43)
  chair(-.66, .72); chair(.66, .72)
  actor(-.66, .72, 7, 0, seat=True, seat_z=0.48, hand_target=(.11, -.36, .955 + .009*sin(t*13)), left_target=(-.11, -.36, .955 + .009*cos(t*12)), expr='focused')
  actor(.66, .72, 8, 0, seat=True, seat_z=0.48, hand_target=(.11, -.36, .955 + .009*sin(t*11)), left_target=(-.11, -.36, .955 + .009*cos(t*10)), expr='pleased')

def store_compare(a, b, mode='shoes'):
 u = q(a, b)
 cam(mix((3.8, -5.3, 2.72), (2.6, -4.7, 2.45), u), (0, .2, 1.04), 4.85, True)
 floor(12, 9, 0xd4cbbd); box(0, 4.4, 1.65, 12, .16, 3.3, 0xf2ede4)
 for sx in [-4, 0, 4]: window(sx, 4.28, 2.0, 2.2, 1.45)
 if mode == 'fridge':
  # Rich appliance showroom: aisle runner, spec stands, plant, 3/4 two-shot with animated gesture!
  bevel(0, -.35, .015, 6.2, 2.1, .03, 0xc2c9cc, r=.01)
  plant(-3.6, 1.8); plant(3.6, 1.8)
  for i in range(3):
   sx = -2.1 + i*2.05
   bevel(sx, 1.25, 1.05, .88, .80, 2.10, 0xdde3e6, r=.035)
   box(sx, .83, 1.48, .82, .025, 1.12, 0xc8d1d6)
   box(sx, .83, .44, .82, .025, .80, 0xc8d1d6)
   box(sx - .32, .80, 1.32, .05, .05, .44, N)
   box(sx + .14, .80, 1.42, .20, .03, .28, 0x263542)
   # Floor spec stand beside each fridge
   box(sx + .68, .85, .48, .22, .12, .96, W)
   box(sx + .68, .78, .82, .20, .01, .24, B)
  # Shopper angled 3/4 toward salesman so she isn't frozen back-to-camera!
  actor(1.05, -.42, 15, face_toward((1.05, -.42), (-.45, -.35)), expr='focused')
  gest = .04 * sin((t - a) * 2.8)
  actor(-.55, -.45, 10, face_toward((-.55, -.45), (1.05, -.42)), hand_target=(.22, -.34, 1.16 + gest), expr='talking')
 else:
  shelf(-2.7, 3.1, 2.3, False); shelf(0, 3.1, 2.3, False); shelf(2.7, 3.1, 2.3, False)
  counter(0, -.15, .83, 2.6, 1.05, 0xc4a17e)
  for i in range(4): shoe(-.9 + i*.60, -.14, .90, [0xebe7de, 0x2a486e, 0xc45a43, 0x5c8a6e][i], s=1.18)
  # Manager arm stays cleanly ABOVE counter (zero table clipping!)
  actor(.25, .68, 6, 0, hand_target=(.22, -.34, 1.16 + .025*sin(t*3)), left_target=(-.22, -.34, 1.12), expr='pleased')
  actor(-.95, -1.08, 13, face_toward((-.95, -1.08), (.15, .45)), expr='neutral')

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
 y_off = (1.0 - u) * 24.0
 rrect(x - w/2, y - h/2 + y_off, w, h, 14, 0xffffff, u, k, 3.2)
 if u > 0.35:
  text(label, x, y + y_off, 24, k, w - 26)

def progress(x, y, w, h, u, k=G, bg=0xe5ddd0):
 rrect(x, y, w, h, 8, bg)
 if u > 0.005: rrect(x, y, w * cl(u), h, 8, k)

def clipped_bar_text(x, y, bw, bh, v, size, k=W):
 if bw < 32: return
 c.save(); c.rectangle(x + 4, y, max(0, bw - 8), bh); c.clip()
 text(v, x + bw/2, y + bh/2, size, k, max(20, bw - 14))
 c.restore()

def paystrip(y, values, starts, labels=None, missed=None, card_appear=None):
 for i, (v, a) in enumerate(zip(values, starts)):
  ca = card_appear[i] if card_appear else 0.0
  if t < ca: continue
  uc = qo(ca, ca + 0.45)
  x = 160 + i*250
  yy = y + (1.0 - uc) * 22
  is_miss = missed and i in missed
  rrect(x, yy, 210, 118, 12, 0xfdf2f0 if is_miss else 0xffffff, uc, R if is_miss else GRID, 2.2)
  if t >= a and not is_miss:
   progress(x + 14, yy + 84, 182, 16, qo(a, a + .55), G)
   amount(v, x + 105, yy + 42, G, 38)
  elif is_miss:
   text('×', x + 105, yy + 44, 38, R)
   text('Unpaid', x + 105, yy + 90, 16, R)
  else:
   text('—', x + 105, yy + 44, 28, INK)
  if labels: text(labels[i], x + 105, yy + 142, 20, INK, 200)

def diagram(kind):
 cream_stage()

 if kind == 'under':
  # Chain-motion budget vs spent: clipped text NEVER overflows bar bounds!
  x0 = 230; px_per_d = 4.65
  text('Budget vs. What You Actually Spent', 640, 74, 32, N)
  bx100 = x0 + 100 * px_per_d
  u_bud = qo(36.92, 37.95)
  text('Budget', x0 - 20, 182, 22, N, 170, 'right')
  bw0 = 100 * px_per_d * u_bud
  rrect(x0, 148, bw0, 68, 8, B)
  if u_bud > 0.55: clipped_bar_text(x0, 148, bw0, 68, '$100', 32, W)
  if t >= 37.70:
   ul = qo(37.70, 38.25)
   dashed_line(bx100, 125, bx100, lerp(125, 540, ul), B, 2.5, (8, 6), 0.75)
   text('$100 budget limit', bx100, 112, 18, B)

  if t >= 38.12:
   u1 = qo(38.12, 39.35)
   text('Total spent', x0 - 20, 310, 22, R, 170, 'right')
   w1 = 100 * px_per_d * u1
   rrect(x0, 276, w1, 68, 8, R)
   if u1 > 0.65: clipped_bar_text(x0, 276, w1, 68, '$100 Sneakers', 24, W)

   text('Paid today', x0 - 20, 444, 22, G, 170, 'right')
   rrect(x0, 410, 100 * px_per_d * u1, 68, 8, 0xe8dfd0, 1, GRID, 2)
   w1p = 25 * px_per_d * u1
   rrect(x0, 410, w1p, 68, 8, 0x267765)
   if u1 > 0.70: clipped_bar_text(x0, 410, w1p, 68, '$25', 24, W)

  if t >= 41.79:
   u2 = qo(41.79, 42.75)
   w2 = 80 * px_per_d * u2
   rrect(x0 + 100 * px_per_d + 4, 276, w2, 68, 8, 0xd96b43)
   if u2 > 0.65: clipped_bar_text(x0 + 100 * px_per_d + 4, 276, w2, 68, '+$80 Jacket', 23, W)
   if t >= 42.19: pill('$180 total', x0 + 180 * px_per_d + 16, 248, R, W, 20, 16, 34)
   w2p = 20 * px_per_d * u2
   rrect(x0 + 25 * px_per_d + 3, 410, w2p, 68, 8, 0x3b967f)
   if u2 > 0.75: clipped_bar_text(x0 + 25 * px_per_d + 3, 410, w2p, 68, '$20', 22, W)

  if t >= 46.80:
   u3 = qo(46.80, 47.65)
   w3 = (55 * px_per_d - 6) * u3
   rrect(x0 + 45 * px_per_d + 6, 410, w3, 68, 8, 0xd3ebe2, 1, G, 2.5)
   if u3 > 0.65: clipped_bar_text(x0 + 45 * px_per_d + 6, 410, w3, 68, '$55 left today', 23, G)

 elif kind == 'introflow':
  # Chain-reaction nodes: each node spawns when its flow arrives!
  text('How the Middleman Gets Paid', 640, 82, 32, N)
  node(210, 315, 'Shopper', B, 230, 96, qo(48.52, 49.05))
  if t >= 48.95:
   node(640, 315, 'Financing Co.', G, 250, 96, qo(48.95, 49.55))
   arrow(332, 315, 508, 315, B, qo(49.20, 50.80))
  if t >= 51.20:
   node(1070, 315, 'Clothing Store', N, 240, 96, qo(51.20, 51.80))
  if t >= 51.83:
   arrow(772, 315, 942, 315, G, qo(51.83, 53.20))
   text('Pays store up front', 857, 266, 18, G, 165)
  if t >= 54.91:
   text('4 × $25 on time', 420, 266, 18, B, 170)
  if t >= 56.35:
   u_ok = qo(56.35, 57.50)
   rrect(255, 425, 330 * u_ok, 56, 10, 0xe2f0e8, 1, G, 2)
   if u_ok > 0.65: text('0% interest • $0 customer fees', 420, 453, 18, G, 310)
  if t >= 60.09:
   uf = qo(60.09, 61.60)
   line(1070, 260, 1070, 182, R, 5)
   arrow(1070, 182, 640, 182, R, uf, 5)
   if uf > 0.85: line(640, 182, 640, 258, R, 5)
   if t >= 61.51: pill('Merchant fee paid by store', 855, 146, R, W, 20, 20, 38)

 elif kind == 'discount':
  text('Storewide $20 Discount', 640, 68, 32, N)
  text('Regular price', 330, 122, 26, B)
  for i in range(6):
   lx = 166 + i*60
   u0 = qo(104.36 + i*.10, 105.0 + i*.10)
   rrect(lx, 175 + 290*(1-u0), 48, 290*u0, 6, B)
  amount('$100', 330, 515, B, 44); text('each buyer', 330, 558, 20, INK)
  if t >= 105.60:
   text('Weekend $20 off', 950, 122, 26, R)
   for i in range(6):
    rx = 786 + i*60
    u = qo(105.80 + i*.32, 107.1 + i*.32)
    cut = 58 * u
    rrect(rx, 175 + cut, 48, 290 - cut, 6, B)
    if cut > 2: rrect(rx, 175, 48, cut, 6, R)
  if t >= 109.50:
   amount('$80', 950, 515, B, 44)
  if t >= 111.71:
   text('−$20 lost on every buyer', 950, 560, 22, R)

 elif kind == 'split':
  # Fixed arrow completion + causal Retailer Pays Fee node spawn!
  text('Installment Option', 640, 74, 32, N)
  u0 = qo(113.56, 114.60)
  amount('$100', 640, 134, B, 54); text('Retail price stays intact', 640, 174, 20, INK)
  progress(190, 205, 900, 88, u0, B)
  for i in range(4):
   x = 190 + 225*i
   if t >= 118.12: line(x, 205, x, 293, W, 5)
   if t >= 121.00 + i * 0.14:
    if i == 0: rrect(x + 8, 213, 209, 72, 7, G)
    text('$25', x + 112, 249, 34, W)
    text('Today' if i == 0 else f'Wk {i*2}', x + 112, 322, 21, G if i == 0 else INK)
  if t >= 123.40:
   uf = qo(123.40, 124.55)
   arrow(640, 352, 640, 456, R, uf, 5.5)
   if uf > 0.72:
    node(640, 505, 'Retailer pays fee', N, 300, 86, qo(124.30, 124.95))

 elif kind == 'fee':
  # ZERO 9-second dead track! Continuous chain-reaction from 126.12 -> 141.80!
  text('Up-Front Payout (5% Illustrative Fee)', 640, 76, 30, N)
  u_ord = qo(126.12, 127.15)
  # Phase 1: $100 order bar builds right on "Take the shoes by themselves" (126.12)
  if t < 134.32:
   text('$100 Shoe Order', 640, 210, 28, B)
   rrect(240, 260, 800 * u_ord, 88, 10, B)
   if u_ord > 0.65: text('$100 Sale', 640, 304, 30, W)
   if t >= 128.56:
    ufee = qo(128.56, 129.40)
    rrect(1040 - 40 * ufee, 260, 40 * ufee, 88, 8, R)
    arrow(1020, 356, 1020, 430, R, ufee, 5.0)
    pill('5% illustrative fee = $5', 860, 466, R, W, 23, 24, 46)
   if t >= 131.0:
    text('Actual merchant rates vary by retailer', 640, 550, 21, INK)
  else:
   # Phase 2: Chain-reaction settlement from Financing Co. -> Retailer!
   node(245, 320, 'Financing Co.', G, 240, 96, qo(134.32, 134.95))
   node(1035, 320, 'Retailer', N, 230, 96, qo(134.60, 135.25))
   pill('5% fee', 640, 146, R, W, 26, 24, 44)
   u = qo(135.50, 140.50)
   rrect(390, 284, 500, 72, 8, 0xe8dfd0)
   rrect(390, 284, 475 * u, 72, 8, G)
   if t >= 138.48: text('On a $100 sale', 640, 246, 22, B)
   if u > 0.55: clipped_bar_text(390, 284, 475 * u, 72, '$95 up front', 25, W)
   if t >= 140.60:
    rrect(865, 284, 25, 72, 4, R)
    arrow(878, 362, 878, 432, R, qo(140.60, 141.35), 4.5)
    text('$5 fee retained', 878, 466, 24, R)

 elif kind == 'settle':
  # Fixed Day-1 Cash Position timing: deficit bar & −$70 land right on 153.12!
  text('End of Day 1: Lender Cash Position', 640, 72, 30, N)
  node(200, 220, 'Shopper', B, 220, 88, qo(145.88, 146.35))
  node(640, 220, 'Lender', G, 220, 88, qo(146.05, 146.55))
  if t >= 146.31:
   arrow(316, 220, 522, 220, G, qo(146.31, 147.30))
   if t >= 146.67: text('+$25 in', 420, 180, 26, G)
  if t >= 149.00:
   node(1080, 220, 'Retailer', N, 220, 88, qo(149.00, 149.45))
   arrow(756, 220, 962, 220, R, qo(149.25, 150.30))
   if t >= 150.00: text('−$95 out', 860, 180, 26, R)
  if t >= 151.18:
   uc = qo(151.18, 151.90)
   rrect(320, 345, 640, 180, 14, 0xffffff, uc, R, 2.8)
   text('Lender cash balance (Day 1)', 640, 382, 21, INK)
   rrect(370, 415, 540, 48, 6, 0xeee6da)
   u_def = qo(152.10, 153.40)
   rrect(640 - 235 * u_def, 415, 235 * u_def, 48, 6, R)
   line(640, 405, 640, 473, N, 3.5)
   text('$0', 640, 494, 17, N)
   if t >= 153.05: amount('−$70 out of pocket', 640, 566, R, 38)

 elif kind == 'timeline':
  text('Six-Week Repayment Schedule', 640, 74, 32, N)
  paystrip(165, ['$25']*4, [0, 156.89, 159.52, 162.52], ['Day 0', 'Week 2', 'Week 4', 'Week 6'],
           card_appear=[155.00, 155.30, 157.80, 160.50])
  if t >= 164.52:
   rrect(160, 410, 960, 140, 14, 0xffffff, qo(164.52, 165.0), GRID, 2)
   amount('$100', 320, 466, G, 46); text('Collected', 320, 514, 21, G)
   if t >= 166.04:
    text('−', 480, 466, 40, INK)
    amount('$95', 640, 466, R, 46); text('Paid to store', 640, 514, 21, R)
   if t >= 169.35:
    text('=', 800, 466, 40, INK)
    amount('$5', 960, 466, B, 48); text('Gross fee', 960, 514, 21, B)

 elif kind == 'costs':
  text('Where That $5 Has to Go', 640, 78, 32, N)
  items = [('Funding cost', 172.20), ('Processing', 174.04), ('Operations', 175.40), ('Credit losses', 176.73)]
  eaten = sum(qo(a, a + 1.0) for _, a in items) / 4.0
  rrect(160, 150, 960, 82, 10, 0xf7e3df, 1, R, 2)
  rem_w = max(20, 960 * (1.0 - 0.88 * eaten))
  rrect(160, 150, rem_w, 82, 10, G)
  text('$5 gross fee', 640, 126, 24, G)
  for i, (nm, a) in enumerate(items):
   x = 220 + i*280
   if t >= a:
    u = qo(a, a + 0.55)
    arrow(x, 240, x, 340, R, u, 4.5)
    if u > 0.65:
     rrect(x - 115, 348, 230, 86, 12, 0xffffff, 1, R, 2.5)
     text(nm, x, 391, 22, R, 206)
  if t >= 179.99:
   pill('Thin margin vanishes fast', 640, 515, R, W, 24, 28, 48)

 elif kind == 'default':
  text('One Unpaid Order', 640, 72, 32, N)
  paystrip(160, ['$25', '—', '—', '—'], [0, 999, 999, 999], ['Day 0', 'Week 2', 'Week 4', 'Week 6'], missed={1, 2, 3})
  if t >= 190.48:
   rrect(360, 390, 560, 130, 14, 0xfdf2f0, qo(190.48, 191.0), R, 2.8)
   text('Paid out $95  •  Collected $25', 640, 428, 21, INK)
   amount('−$70 net loss', 640, 480, R, 46)

 elif kind == 'fourteen':
  text('Breaking Even on One Default', 640, 66, 32, N)
  for i in range(14):
   x = 120 + (i % 7)*108; y = 148 + (i // 7)*132
   st = 194.44 + i * .16
   if t < st - 0.35: continue
   u = qo(st, st + 0.45)
   rrect(x, y, 92, 108, 9, 0xffffff, 1, GRID, 2)
   if u > 0.02:
    h = 88 * u
    rrect(x + 8, y + 98 - h, 76, h, 6, G)
    if u > 0.55: text('$5', x + 46, y + 54, 26, W)
  rrect(920, 148, 245, 240, 12, 0xfdf2f0, 1, R, 3)
  text('1 Default', 1042, 206, 24, INK)
  amount('−$70', 1042, 286, R, 56)
  if t >= 197.24:
   rrect(120, 445, 1045, 96, 12, 0xe2f0e8, qo(197.24, 197.8), G, 2.5)
   text('14 successful orders × $5 = $70  (just to break even)', 642, 493, 27, G, 1000)

 elif kind == 'decision':
  text('Same Cart, Different Incentives', 640, 74, 32, N)
  node(640, 185, 'Shopping Cart', N, 270, 88, qo(210.84, 211.4))
  u1 = qo(211.50, 212.60); u2 = qo(212.00, 213.10)
  arrow(560, 232, 340, 368, B, u1)
  arrow(720, 232, 940, 368, G, u2)
  if u1 > 0.65:
   node(310, 420, 'Retailer', B, 260, 96, qo(212.3, 212.9))
   pill('Approve more buyers ↑', 310, 520, B, W, 22, 22, 44)
  if u2 > 0.65:
   node(970, 420, 'Lender', G, 260, 96, qo(212.8, 213.4))
   pill('Check repayment risk ↓', 970, 520, G, W, 22, 22, 44)

 elif kind == 'report':
  # ZERO 9-second blank white card! Card enters smoothly, rows spawn strictly when spoken!
  uc = qo(216.20, 217.20)
  y0 = 58 + (1.0 - uc) * 35
  rrect(190, y0, 900, 530, 14, 0xffffff, uc, GRID, 2.5)
  rect(190, y0, 900, 86, N, uc)
  text('AFFIRM • FINANCIAL REPORT' if t >= 220.50 else 'RETAILER ECONOMICS • FILING', 230, y0 + 43, 29, W, 620, 'left')
  if t >= 218.20:
   text('Merchant fee revenue by loan type', 230, y0 + 122, 25, INK, 780, 'left')
   line(230, y0 + 154, lerp(230, 1050, qo(218.20, 219.20)), y0 + 154, GRID, 2)
  if t >= 223.40:
   text('0% APR loans', 235, y0 + 216, 26, N, 320, 'left')
   rrect(235, y0 + 244, 760, 54, 8, 0xeee8dc)
   u1 = qo(225.03, 227.30)
   if t >= 225.03:
    rrect(235, y0 + 244, 620 * u1, 54, 8, G)
    if u1 > 0.55: clipped_bar_text(235, y0 + 244, 620 * u1, 54, 'Generally higher merchant fees', 22, W)
  if t >= 228.04:
   text('Interest-bearing loans', 235, y0 + 354, 26, N, 360, 'left')
   rrect(235, y0 + 382, 760, 54, 8, 0xeee8dc)
   u2 = qo(228.44, 230.00)
   if t >= 228.44:
    rrect(235, y0 + 382, 350 * u2, 54, 8, B)
    if u2 > 0.55: clipped_bar_text(235, y0 + 382, 350 * u2, 54, 'Lower merchant fees', 21, W)
  if t >= 221.44:
   text('Relative comparison reported in Affirm filings (illustrative scale)', 640, y0 + 490, 18, INK)

 elif kind == 'research':
  # ZERO pre-drawn future labels, ZERO 6-second Credit Card spoiler!
  text('Journal of Retailing — Price Framing Studies', 640, 68, 30, N)
  base_y = 485
  bars = [
   ('Full price', '$100', 210, B, 311.40, 311.40),
   ('Installment shown', '$25 × 4', 285, G, 314.20, 314.20),
   ('Smaller 1st payment', '$15 today', 345, 0x1b8a6b, 318.12, 318.12),
   ('Credit card', 'No lift', 210, INK, 327.00, 328.20), # Bar on "credit card", "No lift" strictly on 328.20!
  ]
  dashed_line(120, base_y - 210, lerp(120, 1160, qo(311.40, 312.60)), base_y - 210, B, 2, (8, 6), 0.55)
  text('Baseline', 1152, base_y - 224, 16, B, 120, 'right')
  for i, (lbl, sub, hmax, col, st, sub_t) in enumerate(bars):
   if t < st: continue
   x = 180 + i*240
   u = qo(st, st + 0.85)
   h = hmax * u
   rrect(x, base_y - h, 160, h, 8, col)
   text(lbl, x + 80, base_y + 28, 19, N, 190)
   if t >= sub_t:
    text(sub, x + 80, base_y - h - 22, 22, R if i == 3 else col, 170)
  if t >= 330.12:
   pill('Small number leaving your account today drives the lift', 640, 566, G, W, 21, 26, 44)

 elif kind == 'study':
  text('Observed Real-World Shopping Behavior', 640, 78, 32, N)
  data = [('Purchase likelihood', 9, 348.50, 350.20), ('Amount spent per order', 10, 352.96, 355.33)]
  for i, (lbl, num, row_t, lift_t) in enumerate(data):
   if t < row_t: continue
   y = 205 + i*175
   ub = qo(row_t, row_t + 0.75)
   text(lbl, 160, y - 30, 26, N, 600, 'left')
   rrect(160, y, 880 * ub, 66, 8, 0xe8dfd0)
   rrect(160, y, 700 * ub, 66, 8, B)
   if ub > 0.6: text('Before installments', 510, y + 33, 21, W)
   if t >= lift_t:
    u = qo(lift_t, lift_t + 0.85)
    rrect(860, y, 120 * u, 66, 8, G)
    amount('+' + str(num) + '%', 1085, y + 33, G, 42)
  text('Transaction records from a large US retailer', 640, 568, 21, INK)

 elif kind == 'orderfee':
  # Fixed $9 sliver callout & on-time $171 reveal (378.34 -> 379.23)!
  text('Combined Order: Sneakers + Jacket', 640, 76, 32, N)
  u0 = qo(374.04, 374.85)
  amount('$180', 640, 140, B, 58)
  rrect(165, 215, 950 * u0, 96, 10, B)
  if t >= 375.58:
   u = qo(375.58, 377.20)
   rrect(165, 215, 950 * .05 * u, 96, 8, R)
   arrow(189, 316, 189, 344, R, u, 4.0)
  if t >= 377.00:
   amount('$9', 240, 382, R, 50); text('5% fee', 240, 428, 23, R)
  if t >= 378.34:
   u2 = qo(378.34, 379.20)
   rrect(213, 215, 902 * u2, 96, 8, G)
   amount('$171', 895, 382, G, 50); text('Retailer payout', 895, 428, 23, G)

 elif kind == 'margin':
  # ZERO 6-second early spoiler on -$4! Each step + label appears strictly on its spoken cue!
  text('Marginal Profit on the Added Jacket', 640, 74, 32, N)
  base_y = 498; sc = 4.2
  xs = [180, 410, 640, 870]
  labels = ['Jacket sale', 'Wholesale cost', 'Added fee', 'Left for store']
  vals = [80, 40, 4, 36]
  # 387.68 Jacket, 388.94 $40 wholesale, 400.34 "adds $4 to the fee", 402.12 "leaves $36"
  starts = [387.68, 388.94, 400.34, 402.12]
  if 393.64 <= t < 400.34:
   pill('Total fee rises: $5 → $9', 880, 142, R, W, 22, 22, 42)
  for i, (x, lbl, v, st) in enumerate(zip(xs, labels, vals, starts)):
   if t < st: continue
   text(lbl, x + 95, 542, 22, N, 200)
   u = qo(st, st + .70)
   h = v * sc * u
   if i == 0:
    y_top = base_y - h; col = B; txt = '$80'
   elif i == 1:
    y_top = base_y - 80 * sc; col = R; txt = '−$40'
    dashed_line(xs[0] + 190, base_y - 80*sc, x, base_y - 80*sc, INK, 2, (6, 5), 0.55)
   elif i == 2:
    y_top = base_y - 40 * sc; col = R; txt = '−$4'
    dashed_line(xs[1] + 190, base_y - 40*sc, x, base_y - 40*sc, INK, 2, (6, 5), 0.55)
   else:
    y_top = base_y - h; col = G; txt = '$36'
    dashed_line(xs[2] + 190, base_y - 36*sc, x, base_y - 36*sc, INK, 2, (6, 5), 0.55)
   rrect(x, y_top, 190, max(10, h), 8, col)
   amount(txt, x + 95, y_top - 26, col, 36)

 elif kind == 'calendar':
  # Clean card spacing + crisp PAID badge inside Week 0!
  text('Your Upcoming Payment Schedule', 640, 64, 32, N)
  if t >= 427.72:
   pill('$135 remaining over 6 weeks', 640, 122, R, W, 27, 28, 48)
  for i in range(4):
   st = 423.56 + i * 0.45
   if t < st: continue
   uc = qo(st, st + 0.50)
   x = 125 + i*268; y0 = 186 + (1.0 - uc) * 24
   is_today = (i == 0)
   rrect(x, y0, 228, 190, 12, 0xf2f0ea if is_today else 0xffffff, uc, G if is_today else R, 2.5)
   rect(x, y0, 228, 44, G if is_today else N, uc)
   text('TODAY' if is_today else 'FRIDAY', x + 114, y0 + 22, 21, W)
   text('Week ' + str(i*2), x + 114, y0 + 74, 24, INK if is_today else N)
   if t >= 433.72 or is_today:
    amount('$45', x + 114, y0 + 122, G if is_today else R, 38)
   if is_today:
    pill('PAID', x + 114, y0 + 162, G, W, 14, 16, 26)
   if t >= 436.51:
    u = qo(436.51 + i*.22, 437.2 + i*.22)
    arrow(x + 114, 486, x + 114, 388, G, u, 4.5)
    text('Payday', x + 114, 514, 22, G)
  if t >= 438.73:
   line(393, 554, 1157, 554, R, 4)
   text('3 × $45 = $135 remaining', 775, 586, 24, R)
 else:
  raise ValueError(kind)

SHOTS = [
 (0.00,   'apt',       'wide'),
 (7.12,   'apt',       'screen'),
 (18.06,  'apt',       'face',    'close'),
 (20.12,  'apt',       'screen'),
 (26.52,  'apt',       'face',    'shoe_paid'),
 (28.00,  'apt',       'screen'),
 (36.92,  'd',         'under'),
 (48.52,  'd',         'introflow'),
 (62.92,  'apt',       'face',    'close'),
 (66.52,  'apt',       'screen',  'close'),
 (71.00,  'retail',    ''),
 (74.76,  'photo',     ''),
 (78.28,  'warehouse', 'stock'),
 (83.12,  'apt',       'screen',  'ad'),
 (87.32,  'apt',       'screen',  'close'),
 (92.76,  'retail',    ''),
 (96.28,  'apt',       'screen',  'shipping'),
 (97.88,  'apt',       'screen',  'coupon'),
 (99.72,  'apt',       'screen',  'discount'),
 (104.36, 'd',         'discount'),
 (113.56, 'd',         'split'),
 (126.12, 'd',         'fee'),
 (141.80, 'pack',      'shoe'),
 (145.88, 'd',         'settle'),
 (155.00, 'd',         'timeline'),
 (170.12, 'd',         'costs'),
 (182.12, 'door',      ''),
 (188.28, 'd',         'default'),
 (192.56, 'd',         'fourteen'),
 (198.92, 'detail',    'finance'),
 (201.64, 'detail',    'check'),
 (206.36, 'retail',    ''),
 (210.84, 'd',         'decision'),
 (216.20, 'd',         'report'),
 (230.84, 'showroom_a', 'base'),
 (239.08, 'showroom_b', ''),
 (243.32, 'showroom_a', 'offer'),
 (246.36, 'showroom_b', ''),
 (249.76, 'showroom_a', 'offer'),
 (258.84, 'apt',       'wide',    'other'),
 (261.80, 'apt',       'screen',  'other'),
 (272.36, 'apt',       'screen',  'phones'),
 (281.32, 'train',     'noisy'),
 (288.36, 'apt',       'screen',  'phones_offer'),
 (299.48, 'train',     'calm'),
 (302.84, 'research',  '1'),
 (311.40, 'd',         'research'),
 (336.52, 'research',  '2'),
 (341.56, 'apt',       'screen',  'offer'),
 (347.88, 'd',         'study'),
 (356.44, 'store',     'shoes'),
 (362.22, 'store',     'fridge'),
 (368.84, 'apt',       'screen',  'shoe_paid'),
 (371.96, 'apt',       'screen',  'jacket_offer'),
 (374.04, 'd',         'orderfee'),
 (380.44, 'pack',      'shoe'),
 (387.68, 'd',         'margin'),
 (406.80, 'pack',      'jacket'),
 (410.52, 'retail',    ''),
 (416.88, 'apt',       'face',    'close'),
 (423.56, 'd',         'calendar'),
 (440.36, 'apt',       'screen',  'payday'),
 (445.00, 'apt',       'wide',    'payday'),
]
STARTS = [x[0] for x in SHOTS]

def draw(T, w):
 global t, buf, WIDTH, HEIGHT, c
 t = T; WIDTH = w; HEIGHT = w * 9 // 16
 buf = np.empty((HEIGHT, w), np.uint32)
 i = max(0, bisect.bisect_right(STARTS, t) - 1)
 a, kind, mode, *extra = SHOTS[i]
 b = STARTS[i + 1] if i + 1 < len(SHOTS) else DUR
 if kind == 'd':
  buf.fill(0xfff8f3e8)
 else:
  if kind == 'apt': aptshot(a, b, extra[0] if extra else shopstate(), mode)
  elif kind == 'warehouse': warehouse_stock(a, b)
  elif kind == 'photo': photo_studio(a, b)
  elif kind == 'showroom_a': showroom_a(a, b, mode == 'offer')
  elif kind == 'showroom_b': showroom_b(a, b)
  elif kind == 'train': train_scene(a, b, mode == 'calm')
  elif kind == 'detail': office_finance(a, b, mode)
  elif kind == 'research': research_room(a, b, int(mode))
  elif kind == 'store': store_compare(a, b, mode)
  elif kind == 'door': doorstep(a, b)
  elif kind == 'pack': pack_detail(a, b, mode == 'jacket')
  elif kind == 'retail': retail_checkout(a, b)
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
   Image.fromarray(np.stack(((a >> 16) & 255, (a >> 8) & 255, a & 255), 2).astype('uint8')).save('/tmp/eco06v4_' + arg + '.jpg', quality=94)
 else:
  w, f, a, b = map(int, sys.argv[1:])
  for n in range(a, b):
   sys.stdout.buffer.write(draw(n / f, w).tobytes())
