import ctypes as ct, numpy as np, cairo as C, sys, math, bisect, json
from math import sin, cos, pi, sqrt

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
cyl0 = bind('cylinder', [F]*6 + [I, U])
ell0 = bind('ellipsoid', [F]*6 + [U])
tri0 = bind('triangle', [F]*9 + [U])
model0 = bind('model', [I] + [F]*6)
load = bind('load_model', [ct.c_char_p], I)
proj = bind('project', [F]*3 + [ct.POINTER(F)])

models = {n: load(('models/' + n + '.bin').encode()) for n in ('house', 'neighbor', 'truck', 'excavator')}
assert min(models.values()) >= 0

N = 0x162d41; B = 0x285d9c; G = 0x267765; R = 0xc24d3b
W = 0xf8f3e8; W2 = 0xf0e7d6; GRID = 0xe3d8c3; INK = 0x3b4d5c; Y = 0xe5a93c; WOOD = 0xad794f

def color(k): return tuple(((k >> i) & 255) / 255.0 for i in (16, 8, 0))
def cl(x): return max(0.0, min(1.0, x))
def smooth(x): x = cl(x); return x * x * (3.0 - 2.0 * x)
def q(a, b): return smooth((t - a) / max(1e-6, b - a))
def lerp(a, b, u): return a + (b - a) * u
def mix(a, b, u): return tuple(lerp(x, y, u) for x, y in zip(a, b))

def box(x, y, z, a, b, c0, k=N, yaw=0, pitch=0): box0(x, y, z, a, b, c0, yaw, pitch, k)
def ell(x, y, z, a, b, c0, k): ell0(x, y, z, a, b, c0, k)
def cyl(x, y, z, a, b, h, k, axis=0): cyl0(x, y, z, a, b, h, axis, k)
def mesh(n, x, y, z=0, s=1, yaw=0, clip=0): model0(models[n], x, y, z, s, yaw, clip)
def triangle(a, b, c0, k): tri0(*a, *b, *c0, k)

def cam(p, target, w, indoor=False):
 begin(buf.ctypes.data, WIDTH, HEIGHT, *p, *target, w, int(indoor))

def shot(a, b, p1, p2, target1, target2, w1, w2=None, indoor=False):
 u = q(a, b)
 cam(mix(p1, p2, u), mix(target1, target2, u), lerp(w1, w1 if w2 is None else w2, u), indoor)

# ---------- 3D Architectural Block Lettering ----------
_FONT3D = {
 'A': ('010','101','111','101','101'), 'B': ('110','101','110','101','110'),
 'C': ('011','100','100','100','011'), 'D': ('110','101','101','101','110'),
 'E': ('111','100','110','100','111'), 'F': ('111','100','110','100','100'),
 'G': ('011','100','101','101','011'), 'H': ('101','101','111','101','101'),
 'I': ('111','010','010','010','111'), 'L': ('100','100','100','100','111'),
 'M': ('101','111','111','101','101'), 'N': ('101','111','111','111','101'),
 'O': ('010','101','101','101','010'), 'P': ('110','101','110','100','100'),
 'R': ('110','101','110','101','101'), 'S': ('011','100','010','001','110'),
 'T': ('111','010','010','010','010'), 'U': ('101','101','101','101','111'),
 'Y': ('101','101','010','010','010'), ' ': ('00','00','00','00','00'),
}
def text3d(s, cx, y, cz, px=0.11, col=N):
 glyphs = [_FONT3D.get(ch, _FONT3D[' ']) for ch in s.upper()]
 total_cols = sum(len(g[0]) + 1 for g in glyphs) - 1
 x_cur = cx - (total_cols * px) / 2.0
 z_top = cz + (5 * px) / 2.0
 for g in glyphs:
  cols = len(g[0])
  for r, row in enumerate(g):
   for ci, ch in enumerate(row):
    if ch == '1':
     box(x_cur + (ci + 0.5) * px, y, z_top - (r + 0.5) * px, px * 1.04, 0.09, px * 1.04, col)
  x_cur += (cols + 1) * px

# ---------- Part 1 + Part 2 Character Roster ----------
ROSTER = {
 0:  (0x563326, 0xeab480, 0xc85a48, 0x9e3f33, True,  None),
 1:  (0x42352b, 0xe0a576, 0x2867a0, 0x29394a, False, None),
 2:  (0xb6aea2, 0xe3ba89, 0x397a6b, 0x3c454a, False, None),
 4:  (0x5c3c26, 0xe3ab79, 0xdb8830, 0x354759, False, 'hardhat'),
 5:  (0x1f1b18, 0x8d5534, 0x475059, 0x2a3036, False, 'tie_blue'),
 9:  (0x4a3b2c, 0xdca070, 0x5d6e78, 0x2f3b42, False, 'cap_blue'),
 10: (0x1c1816, 0x7a482c, 0x6b2f38, 0x292528, False, 'tie_gold'),
 20: (0x2e251e, 0xd49c6e, 0x3d7d6e, 0x2a3c4a, False, 'hardhat'),
 21: (0x7a4b2a, 0xf0c299, 0x5c6f82, 0x2b3642, True,  'hardhat'),
 22: (0x38281d, 0xe0a878, 0x6a558c, 0x303645, False, None),
 23: (0x8c877d, 0xdba476, 0x7a5c43, 0x2e3136, False, 'glasses'),
 24: (0x241c19, 0xa86f46, 0x2e6685, 0x222d38, False, 'cap_blue'),
 25: (0x6e472b, 0xe8b587, 0xb87532, 0x3a424d, False, 'hardhat'),
 26: (0x1e1815, 0x965e3c, 0x527a58, 0x2f3d32, True,  None),
 30: (0xcfcfca, 0xe8b688, 0xa8584d, 0x6e3a35, True,  'glasses'),
 31: (0xc4c4be, 0xdeb082, 0x355c82, 0x2c3642, False, 'glasses'),
}

def local_box(origin, yaw, p, d, k, pitch=0):
 x, y, z = origin; u, v, w = p
 box(x+cos(yaw)*u-sin(yaw)*v, y+sin(yaw)*u+cos(yaw)*v, z+w, *d, k, yaw, pitch)

def person(x, y, role=1, yaw=0, walking=False, hold=None, step=0, z=0, reach=0, scale=1):
 hair, skin, top, bottom, female, acc = ROSTER[role]
 o = (x, y, z); s = scale
 def part(p, d, k, pitch=0):
  local_box(o, yaw, tuple(a*s for a in p), tuple(a*s for a in d), k, pitch)
 leg = step if walking else 0
 if female:
  for i in [-1, 1]:
   ang = i*.30*sin(leg) if walking else 0
   dy = .18*sin(ang); lift = max(0, .06*i*cos(leg)) if walking else 0
   part((i*.10, dy/2, .26+lift/2), (.13, .14, .34), skin, -ang)
   part((i*.10, dy-.04, .07+lift), (.17, .26, .13), 0x2e2629)
  part((0, 0, .50), (.56, .38, .22), bottom); part((0, 0, .68), (.50, .34, .24), bottom)
  part((0, 0, .99), (.44, .28, .44), top); part((0, -.148, 1.13), (.14, .02, .12), skin)
  part((0, 0, 1.26), (.14, .15, .12), skin); part((0, 0, 1.50), (.42, .37, .41), skin)
  part((0, .01, 1.72), (.47, .43, .13), hair); part((0, .20, 1.36), (.48, .15, .64), hair)
  for i in [-1, 1]:
   part((i*.22, .03, 1.44), (.11, .30, .48), hair)
   part((i*.095, -.192, 1.515), (.042, .014, .065), N)
   part((i*.095, -.195, 1.585), (.080, .014, .020), hair)
  part((0, -.205, 1.435), (.095, .018, .024), 0xb54848)
  for i in [-1, 1]:
   if hold:
    part((i*.27, -.07, .98), (.12, .14, .33), top, -.55)
    part((i*.20, -.28, .93), (.12, .29, .12), skin); part((i*.20, -.43, .93), (.13, .12, .13), skin)
   else:
    a = i*.28*sin(leg) if walking else -reach*.8
    part((i*.28, .13*sin(a), .98), (.12, .14, .34), top, a); part((i*.28, .26*sin(a), .76), (.12, .14, .18), skin)
 else:
  for i in [-1, 1]:
   ang = i*.32*sin(leg) if walking else 0
   dy = .20*sin(ang); lift = max(0, .07*i*cos(leg)) if walking else 0
   part((i*.115, dy/2, .40+lift/2), (.20, .22, .62), bottom, -ang)
   part((i*.115, dy-.053, .085+lift), (.23, .35, .16), 0x202c35)
  part((0, 0, .995), (.52, .32, .46), top); part((0, -.171, 1.03), (.055, .025, .40), 0xe5dac6)
  if acc == 'tie_blue': part((0, -.188, 1.09), (.075, .023, .30), B)
  elif acc == 'tie_gold': part((0, -.188, 1.09), (.075, .023, .30), Y)
  part((0, 0, 1.27), (.16, .17, .12), skin); part((0, 0, 1.52), (.45, .39, .43), skin)
  part((0, .025, 1.74), (.48, .42, .12), hair); part((-.166, -.015, 1.65), (.13, .43, .13), hair)
  for i in [-1, 1]:
   part((i*.106, -.202, 1.535), (.043, .014, .067), N)
   part((i*.105, -.205, 1.611), (.085, .014, .023), hair)
  part((0, -.217, 1.46), (.096, .018, .022), 0x8f5240)
  for i in [-1, 1]:
   if hold:
    part((i*.31, -.075, .99), (.14, .16, .35), top, -.55)
    part((i*.225, -.29, .94), (.14, .31, .14), top); part((i*.22, -.445, .94), (.155, .13, .15), skin)
   else:
    a = i*.30*sin(leg) if walking else -reach*.8
    part((i*.33, .14*sin(a), .99), (.15, .16, .38), top, a); part((i*.33, .28*sin(a), .77), (.15, .18, .17), skin)
 if acc == 'hardhat':
  part((0, 0, 1.76), (.53, .48, .10), Y); part((0, -.02, 1.80), (.40, .36, .13), Y)
 elif acc == 'cap_blue':
  part((0, 0, 1.75), (.48, .44, .11), B); part((0, -.26, 1.71), (.44, .18, .05), B)
 elif acc == 'glasses':
  # Delicate open reading-glass rims (NOT solid black sunglasses!)
  gz = 1.515 if female else 1.535
  gy = -.208 if female else -.216
  for i in [-1, 1]:
   part((i*.10, gy, gz + .046), (.115, .014, .016), 0x5c6873) # thin top wire rim
   part((i*.10, gy, gz - .046), (.115, .014, .016), 0x5c6873) # thin bottom wire rim
   part((i*.152, gy, gz), (.016, .014, .095), 0x5c6873)       # outer side rim
   part((i*.048, gy, gz), (.016, .014, .095), 0x5c6873)       # inner side rim
  part((0, gy, gz + .018), (.072, .014, .016), 0x5c6873)      # nose bridge
 if hold == 'paper': part((0, -.44, 1.07), (.40, .026, .29), W, -.22)
 elif hold == 'redpaper':
  part((0, -.44, 1.07), (.42, .026, .30), 0xfae6e3, -.22)
  part((0, -.455, 1.18), (.36, .01, .06), R, -.22)
 elif hold == 'clipboard':
  part((0, -.44, 1.07), (.36, .035, .44), WOOD, -.28)
  part((0, -.46, 1.07), (.30, .01, .36), W, -.28)
 elif hold == 'phone':
  part((.25, -.28, 1.38), (.07, .05, .16), N)
 elif hold == 'tool':
  part((0, -.46, 1.04), (.40, .11, .08), N)

# ---------- 3D World Builders ----------
def tree(x, y, s=1):
 cyl(x, y, .95*s, .16*s, .16*s, 1.9*s, 0x876344)
 for a, b, z, rx, k in [(0,0,2.2,1.15,0x446f50),(-.5,.1,2.3,.78,0x668f51),(.47,.12,2.55,.8,0x5b884d),(0,-.26,2.93,.82,0x82a15d)]:
  ell(x+a*s, y+b*s, z*s, rx*s, rx*s, .92*rx*s, k)

def shrubs(x, y):
 for i in range(5): ell(x+.36*i, y, .25, .25, .28, .27, [0x66844b, 0x456a46][i%2])

def lawn(x, y, w, d, col=0x96b47b): box(x, y, -.071, w, d, .1, col)
def pavement(x, y, w, d, z=.015, k=0xbfbeb2): box(x, y, z, w, d, .04, k)
def mailbox(x, y):
 box(x, y, .42, .09, .09, .84, 0x856848); box(x, y, .89, .34, .5, .26, N); box(x+.18, y, .94, .035, .2, .15, R)

def roof(x, y, w, d, z, h, k):
 a=(x-w/2,y-d/2,z); b=(x+w/2,y-d/2,z); c0=(x+w/2,y+d/2,z); d0=(x-w/2,y+d/2,z)
 e=(x-w/2,y,z+h); f=(x+w/2,y,z+h)
 for v in [(a,b,f),(a,f,e),(d0,e,f),(d0,f,c0),(a,e,d0),(b,c0,f)]: triangle(*v, k)

def framed_house(cx, cy, u_build):
 # Realistic house framing: sill plates, studs, window/door headers, partial OSB sheathing, top plates & gable roof
 h = 2.85 * cl(u_build * 1.4)
 if h < 0.05: return
 # Bottom sill plate
 for yy in (-3.4, 3.4): box(cx, cy+yy, .34, 9.6, .18, .12, WOOD)
 for xx in (-4.75, 4.75): box(cx+xx, cy, .34, .18, 6.8, .12, WOOD)
 # Front & back vertical wall studs
 for i in range(9):
  xx = cx - 4.75 + i * 1.1875
  for yy in (-3.4, 3.4): box(xx, cy+yy, .38+h/2, .14, .14, h, 0xc99a62)
 for j in range(5):
  yy = cy - 2.3 + j * 1.15
  for xx in (-4.75, 4.75): box(cx+xx, yy, .38+h/2, .14, .14, h, 0xc99a62)
 # Window headers & sills on front wall + door header
 if u_build > 0.35:
  box(cx - 2.4, cy - 3.4, 2.35, 2.4, .16, .18, WOOD)
  box(cx - 2.4, cy - 3.4, 1.15, 2.4, .16, .12, WOOD)
  box(cx + 2.4, cy - 3.4, 2.35, 2.4, .16, .18, WOOD)
  box(cx + 2.4, cy - 3.4, 1.15, 2.4, .16, .12, WOOD)
  box(cx, cy - 3.4, 2.55, 1.4, .16, .18, WOOD)
 # Top wall plates
 if u_build > 0.45:
  for yy in (-3.4, 3.4): box(cx, cy+yy, 3.24, 9.7, .18, .14, WOOD)
  for xx in (-4.75, 4.75): box(cx+xx, cy, 3.24, .18, 7.0, .14, WOOD)
 # Partial OSB wall sheathing panels (gives unmistakable house-under-construction silhouette!)
 if u_build > 0.55:
  sh = 2.6 * q(0, 1) if False else 2.6 * cl((u_build - 0.55) / 0.35)
  box(cx - 4.78, cy, .42 + sh/2, .08, 6.7, sh, 0xd9be8c)
  box(cx + 4.78, cy, .42 + sh/2, .08, 6.7, sh, 0xd9be8c)
  box(cx, cy + 3.42, .42 + sh/2, 9.5, .08, sh, 0xd9be8c)
  # Front lower sheathing below windows
  box(cx - 2.4, cy - 3.42, .75, 4.4, .08, .72, 0xd9be8c)
  box(cx + 2.4, cy - 3.42, .75, 4.4, .08, .72, 0xd9be8c)
 # Roof trusses / gable
 if u_build > 0.68:
  ur = cl((u_build - 0.68) / 0.32)
  roof(cx, cy, 9.8, 7.2, 3.30, 1.95 * ur, 0xc2935c)

def scattered_debris(cx, cy, remain):
 # Irregular charred beams, broken rafters & rubble chunks (zero neat grid!)
 if remain <= 0.04: return
 pieces = [
  (-2.8, -1.2, 2.6, .24, .22, .45, .18, 0x383430),
  (-1.1,  0.8, 3.1, .20, .20, -.62, .25, 0x4d433b),
  ( 0.6, -1.6, 2.2, .28, .22, 1.15, -.15, 0x2e2b28),
  ( 1.9,  0.5, 2.9, .22, .20, -.30, .22, 0x5c4f44),
  (-0.3,  1.9, 1.8, .32, .26, .82, .10, 0x3b3632),
  ( 2.8, -0.9, 1.4, .55, .42, .35, 0.0, 0x4a4540),
  (-2.1,  1.4, 1.2, .75, .48, -.40, 0.0, 0x57524c),
  ( 0.2, -0.2, 1.6, .90, .52, .22, 0.0, 0x3d3834),
 ]
 n_show = max(1, int(len(pieces) * remain + 0.5))
 for dx, dy, a, b, c0, yw, pt, col in pieces[:n_show]:
  box(cx + dx, cy + dy, .28 + c0*0.5*remain, a, b, c0*remain, col, yw, pt)

def car(x, y, yaw=0, k=B):
 def cp(p, d, col): local_box((x, y, 0), yaw, p, d, col)
 cp((0,0,.53),(4.05,1.72,.62),k); cp((.2,0,1.03),(2.35,1.48,.60),k)
 cp((.19,0,1.13),(1.95,1.51,.37),0x92b8c4); cp((.19,0,1.37),(2.05,1.54,.10),k)
 for dx in (-1.26, 1.26):
  for dy in (-.86, .86):
   X = x+cos(yaw)*dx-sin(yaw)*dy; Y0 = y+sin(yaw)*dx+cos(yaw)*dy
   cyl(X, Y0, .38, .37, .37, .24, N, 1)

def truck(x, y, yaw=0, closed=True):
 mesh('truck', x, y, 0, 1, yaw)
 if closed: local_box((x, y, 0), yaw, (1.02, 0, 2.18), (3.15, 2.5, 2.2), 0xe3e2d3)

def van(x, y, yaw=0, k=W, stripe=B):
 def vp(p, d, col): local_box((x, y, 0), yaw, p, d, col)
 vp((0,0,.95),(4.8,1.95,1.55),k)
 vp((0,0,.85),(4.84,1.98,.24),stripe)
 vp((-1.75,0,1.25),(1.1,1.75,.68),0x6c96ab)
 vp((.4,0,1.82),(3.2,.18,.12),0x7c858c)
 for dx in (-1.55, 1.45):
  for dy in (-.96, .96):
   X = x+cos(yaw)*dx-sin(yaw)*dy; Y0 = y+sin(yaw)*dx+cos(yaw)*dy
   cyl(X, Y0, .42, .40, .40, .26, N, 1)

def dumpster(x, y, fill=0.5):
 box(x, y, .85, 4.4, 2.2, 1.5, 0x3b6352)
 box(x, y, 1.62, 4.5, 2.3, .12, 0x2c4a3d)
 if fill > 0.05:
  for i in range(6):
   box(x-1.4+i*.55, y+((i%2)-.5)*.4, 1.1+.4*fill, .65, .65, .65*fill, [0x4a4540, 0x6b5c4d, 0x3b3835][i%3], i*.4)

def ladder(x, y, h=3.8, yaw=0):
 # Aluminum extension ladder leaning cleanly against front eave
 for dx in (-0.28, 0.28):
  local_box((x, y, 0), yaw, (dx, 0, h/2), (.07, .07, h), 0xc4ccd1, .28)
 for r in range(1, 9):
  rz = r * (h / 9.2)
  ry = (rz - h/2) * sin(.28)
  local_box((x, y, 0), yaw, (0, ry, rz), (.58, .05, .05), 0xd8dfe3, .28)

def scaffold(x, y, w=4.6, h=2.55):
 # Clean tubular steel scaffolding platform standing outside the front wall (zero mesh clipping!)
 for sx in (x - w/2, x + w/2):
  for sy in (y - .55, y + .55):
   cyl(sx, sy, h/2, .06, .06, h, 0x6e7b85)
 box(x, y, h, w + .2, 1.25, .10, WOOD)
 box(x, y - .55, h + .52, w + .1, .06, .06, 0x6e7b85) # safety rail

def parcel(x, kind='house', storm_after=False):
 lawn(x, 2, 15.8, 22); pavement(x+4, -6.4, 4.1, 7.1); pavement(x-2, -5.7, 1.1, 6)
 mesh(kind, x, 0, 0, 1 if kind=='house' else 1.35)
 shrubs(x-5, -4.3); mailbox(x-2.8, -9.8)
 tree(x-6.6, 6, 1.45); tree(x+6.7, -7.2, .94)
 if storm_after:
  # Grounded hailstorm aftermath: scattered white hail pellets, fallen shingle scraps & orange cone (NO floating roof boxes!)
  for i in range(10):
   hx = x - 5.0 + (i * 2.7) % 10.5
   hy = -5.2 - (i * 1.9) % 4.5
   ell(hx, hy, .08, .12, .12, .07, 0xeef5fa)
  box(x - 3.5, -6.5, .07, .75, .45, .06, 0x3b444c, .4)
  box(x + 1.2, -7.2, .07, .65, .38, .06, 0x3b444c, -.6)
  cyl(x + 2.2, -9.2, .35, .18, .18, .70, 0xe86c2c) # safety cone on driveway

def street(others=True, storm_after=False):
 box(0, -24, -.10, 200, 104, .10, 0x86a870 if storm_after else 0x92b47b)
 pavement(0, -12, 145, 3, .025, 0xcac8b7); pavement(0, -17, 145, 7, .01, 0x58646d)
 pavement(0, -21.2, 145, 1.2, .025, 0xcac8b7)
 for j in range(-16, 17): pavement(j*4, -17, 2, .095, .045, 0xf2e7cb)
 parcel(-8, storm_after=storm_after); parcel(8, storm_after=storm_after)
 if others:
  for x in (-40, -24, 24, 40): parcel(x, 'neighbor', storm_after=storm_after)
  for i in range(16): tree(-62+i*8.2, 19+(i%3)*2, 1.3+.18*(i%4))

def sofa(x, y):
 box(x, y, .43, 3.5, 1.11, .53, 0x507b7c); box(x, y+.44, 1.0, 3.5, .28, .97, 0x376768)
 for i in [-1, 1]: box(x+1.64*i, y, .77, .32, 1.1, .57, 0x356369)
 for i in [-1, 0, 1]: box(x+i*.99, y-.1, .72, .94, .8, .17, 0x6f9690)
 for i in [-1, 1]: box(x+i*1.30, y+.32, 1.03, .45, .25, .45, 0xd2a66c)

def desk(x, y, w=2.6):
 box(x, y, .81, w, 1.1, .12, WOOD)
 for a in (-1, 1):
  for b in (-1, 1): box(x+a*(w/2-.1), y+b*.43, .38, .13, .12, .76, 0x695b4c)

def laptop(x, y, z=.89, yaw=0):
 local_box((x,y,z), yaw, (0,0,.025), (.74,.48,.045), N)
 local_box((x,y,z), yaw, (0,.24,.26), (.74,.045,.47), N)
 local_box((x,y,z), yaw, (0,.21,.27), (.66,.01,.36), 0x6a9aaf)

def room(office=False, empty=False, utility=False):
 floor = 0xb7a18a if utility else 0xc39c76
 box(0, 0, -.09, 11, 8, .18, floor)
 for i in range(-5, 6): box(i, 0, .012, .012, 8, .006, 0x9a785e)
 box(0, 3.9, 1.6, 11, .16, 3.2, 0xd4d8ce if office else 0xe3d4bc)
 box(-5.4, 0, 1.6, .18, 8, 3.2, 0xc8c6b8)
 if not utility:
  for x in (-3.25, 3.25):
   box(x, 3.792, 1.9, 2.9, .018, 1.7, 0x8db5ca)
   for dx in [-1.45, 0, 1.45]: box(x+dx, 3.75, 1.9, .071, .08, 1.79, W)
   for z in [1.07, 1.9, 2.75]: box(x, 3.75, z, 2.99, .08, .07, W)
   box(x, 3.65, 1.02, 3.12, .32, .09, W)
 if not empty and not office and not utility:
  sofa(0, 2.55); box(0, -.2, .025, 4.9, 2.7, .024, 0xceb99b)
  box(0, -.2, .48, 1.7, .85, .13, WOOD)
  for dx in (-.7, .7):
   for ddy in (-.30, .30): box(dx, -.2+ddy, .22, .08, .08, .44, 0x685346)
  box(4.1, 3.0, .67, 1.58, .69, 1.34, WOOD); ell(4.1, 3.0, 1.60, .32, .3, .40, 0x668054)

def office(desk_x=0.0, cab_left=True):
 room(True)
 xs = [-4.0, 4.35] if cab_left else [4.35]
 for x in xs:
  box(x, 3.0, .95, 1.2, .75, 1.9, 0x8c9c99)
  for z in [.42, 1.0, 1.57]:
   box(x, 2.60, z, .94, .07, .44, 0xadb7ae); box(x, 2.55, z, .32, .04, .045, N)
 desk(desk_x, .7, 3.4); laptop(desk_x+.45, .8)

def fire_ribbons(cx, cy, u):
 # Clean tapered 3D flame pyramids + soft light-grey rising smoke wisps (zero traffic cones or bowling balls!)
 if u <= 0.02: return
 spots = [(-2.6, -2.2), (-1.1, -1.8), (0.4, -2.0), (-1.8, 0.2), (0.2, 0.4), (-3.2, -0.5)]
 for i, (dx, dy) in enumerate(spots):
  fx, fy = cx + dx, cy + dy
  h = (2.1 + 1.4 * abs(sin(t*7.2 + i*1.3))) * u
  w = 0.65 * u
  tip = (fx + 0.25*sin(t*9 + i), fy, 1.1 + h)
  # 2 crossed triangles per flame tongue
  col_out = 0xe04a26 if i % 2 == 0 else 0xf07a24
  triangle((fx-w, fy, 0.9), (fx+w, fy, 0.9), tip, col_out)
  triangle((fx, fy-w, 0.9), (fx, fy+w, 0.9), tip, 0xf7b93e)
  # Soft flat rising smoke wisps drifting upward
  phase = (t * 0.55 + i * 0.19) % 1.0
  sz = 2.8 + phase * 5.2
  sr = (0.45 + phase * 0.55) * u
  ell(fx + sin(t + i)*0.4, fy + phase*0.6, sz, sr, sr, sr*0.42, 0x9aa3ab if phase > 0.4 else 0x778088)

def materials_yard():
 for i in range(6):
  for j in range(3): box(4.5+i*.20, -2.5, .10+j*.14, .13, 3.5, .12, WOOD)
 for i in range(5):
  for j in range(3): box(4.3+i*.28, 1.5, .14+j*.15, .25, 1.35, .13, 0xaeb2b2)
 for i in range(3):
  box(8.3, 1.4+i*.6, .75, .13, .52, 1.5, 0x8bb5c4); box(8.22, 1.4+i*.6, .75, .045, .61, .07, W)

# ---------- 2D Econova Cream-Grid & Vector Helpers ----------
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

def text(v, x, y, size, k=N, w=1100, align='center'):
 c.set_font_size(size); v = str(v)
 ext = c.text_extents(v)
 if ext.width > w and ext.width > 1:
  c.set_font_size(size * w / ext.width); ext = c.text_extents(v)
 c.set_source_rgb(*color(k))
 ox = ext.width/2 if align=='center' else (ext.width if align=='right' else 0)
 c.move_to(x - ox - ext.x_bearing, y - ext.height/2 - ext.y_bearing)
 c.show_text(v); c.new_path()

def pill(v, x, y, k=N, tc=W, size=20, pad_x=22, h=40):
 c.set_font_size(size); ext = c.text_extents(str(v))
 pw = min(1160, ext.width + pad_x*2)
 rrect(x - pw/2, y - h/2, pw, h, h/2, k); text(v, x, y, size, tc, pw - 16)

def cream_stage():
 rect(0, 0, 1280, 720, W, 1.0)
 c.set_source_rgba(*color(GRID), 0.70); c.set_line_width(1.3)
 hy = 425
 for i in range(1, 10):
  yy = hy + (i/9.0)**1.65 * 295; c.move_to(0, yy); c.line_to(1280, yy); c.stroke()
 for i in range(-12, 13):
  c.move_to(640 + i*62, hy); c.line_to(640 + i*185, 720); c.stroke()
 c.set_source_rgba(*color(GRID), 0.28); c.set_line_width(1.0)
 for gx in range(80, 1280, 80): c.move_to(gx, 0); c.line_to(gx, hy); c.stroke()
 for gy in range(80, hy, 80): c.move_to(0, gy); c.line_to(1280, gy); c.stroke()

def pxy(p):
 a = (F*3)(); proj(*p, a)
 return a[0]*1280/WIDTH, a[1]*720/HEIGHT

def worldlabel(x, y, z, label, col=N, alpha=1.0): overlays.append(('label', (x,y,z), label, col, alpha))

# ---------- PART 2 V3 SCENE CHOREOGRAPHY (00:00.00 -> 07:43.00 / 463s) ----------
use_3d = True

def scene():
 global use_3d
 use_3d = True

 # === ACT 1: EXACT PART 1 HANDOFF -> LAND vs STRUCTURE & REBUILD (00:00 - 01:11.84) ===
 # 00:00.00 - 00:13.36: Exact Part 1 V6 handoff -> House lifts off green land -> Well-framed School & Market
 if t < 13.36:
  shot(0.0, 13.36, (17,-20,14), (-12,-30,15), (0,0,2), (1.5,-2.5,2.2), 22, 34)
  lawn(0, 0, 54, 42); pavement(0, 0, 21, 12, .02, 0xd1cfbf)
  materials_yard()
  u_lift = q(0.9, 4.8)
  if u_lift > 0.01:
   box(-4, 0, .055 * u_lift, 12.8 * u_lift, 9.0 * u_lift, .11 * u_lift, 0x6ea362)
  mesh('house', -4, 0, 3.2 * u_lift)
  lbl_a = 1.0 - q(0.15, 0.95)
  if lbl_a > 0.02:
   worldlabel(-4, -5, 7.4, 'REPLACEMENT COST', N, lbl_a)
   worldlabel(5, -4.5, .75, 'Framing', N, lbl_a)
   worldlabel(5, .8, .80, 'Roofing', N, lbl_a)
   worldlabel(8.3, .8, 1.35, 'Windows', N, lbl_a)
  if t >= 5.5:
   # Commute road, School & Market framed cleanly inside the 16:9 viewport!
   pavement(0, -11.5, 68, 4.2, .02, 0x58646d)
   car(-16 + (t-5.5)*4.2, -11.5, pi, B)
   if t >= 8.2:
    box(6.5, 8.5, 1.8, 7.2, 4.6, 3.6, 0xb0634b); roof(6.5, 8.5, 7.6, 5.0, 3.6, 1.2, 0x455866)
    box(6.5, 6.14, 2.7, 5.2, .08, .75, N); text3d('SCHOOL', 6.5, 6.08, 2.7, px=0.10, col=W)
   if t >= 10.6:
    box(11.5, -5.2, 1.4, 6.2, 4.2, 2.8, 0xd8c3a5); roof(11.5, -5.2, 6.6, 4.6, 2.8, 0.9, G)
    box(11.5, -7.36, 2.2, 5.0, .08, .68, W); text3d('MARKET', 11.5, -7.42, 2.2, px=0.095, col=N)

 # 00:13.36 - 00:27.30: Tapered ribbon fire -> Untouched green land -> Realistic house framing!
 elif t < 27.30:
  shot(13.36, 27.30, (-12,-28,14), (16,-23,12), (-4,0,2), (-4,0,2), 28, 24)
  lawn(0, 0, 48, 38); pavement(0, -12, 56, 4.2, .01, 0x58646d)
  box(-4, 0, .06, 13.0, 9.2, .12, 0x6ea362)
  if t < 17.8:
   burn = q(13.6, 17.2)
   if burn < 0.85: mesh('house', -4, 0, 0, 1, 0, lerp(6.2, 0.4, burn))
   box(-4, 0, .14, 10.2, 7.6, .28, 0x3b3835)
   fire_ribbons(-4, 0, 1.0 - 0.5*q(16.2, 17.8))
  else:
   box(-4, 0, .14, 10.2, 7.6, .28, 0x595550)
   if t >= 19.5:
    framed_house(-4, 0, q(19.5, 26.2))

 # 00:27.30 - 00:38.08: Bulk Developer Subdivision (5 houses in assembly-line stages)
 elif t < 38.08:
  shot(27.30, 38.08, (32,-38,20), (-14,-34,17), (0,0,2), (0,0,2), 56, 48)
  box(0, -10, -.10, 160, 90, .10, 0xa89474)
  pavement(0, -12, 120, 5.5, .01, 0x58646d)
  for idx, hx in enumerate([-26, -13, 0, 13, 26]):
   box(hx, 0, .12, 9.8, 7.4, .24, 0xd2c8b6)
   if idx <= 1: mesh('house', hx, 0, .24)
   elif idx == 2: mesh('house', hx, 0, .24, 1, 0, 3.8)
   elif idx == 3: framed_house(hx, 0, 0.92)
   else: framed_house(hx, 0, 0.48)
  for px in (-18, -5, 8, 20):
   for j in range(4): box(px, -7.2, .20+j*.22, 3.4, 1.5, .18, WOOD if px<5 else 0xaeb2b2)
  truck(lerp(-28, 18, q(28.0, 36.5)), -12.2, pi)
  u_c = q(34.0, 37.8)
  person(lerp(-6, 7, u_c), -5.0, 4, -pi/2, True, step=t*8)
  person(lerp(-8, 5, u_c), -5.8, 20, -pi/2, True, step=t*8+1.2)

 # 00:38.08 - 00:59.14: Single Damaged House Rebuild (scattered debris -> foundation -> well-framed vans & active workers!)
 elif t < 59.14:
  shot(38.08, 59.14, (20,-29,14), (12,-28,12), (6,-4.5,1.8), (6,-4.5,1.8), 30, 29)
  box(0, -24, -.10, 200, 104, .10, 0x92b47b)
  pavement(0, -12, 145, 3, .025, 0xcac8b7); pavement(0, -17, 145, 7, .01, 0x58646d)
  parcel(-8); parcel(24, 'neighbor'); parcel(-24, 'neighbor')
  lawn(8, 2, 15.8, 22); pavement(12, -6.4, 4.1, 7.1)
  box(8, 0, .14, 10.4, 7.6, .28, 0x6e6a64)
  if t < 45.2:
   u_d = q(42.5, 45.0)
   scattered_debris(8, 0, 1.0 - 0.85*u_d)
   mesh('excavator', lerp(2.5, 4.8, q(41.5, 44.5)), -2.5, 0, .75, .2)
   dumpster(13.5, -9.5, 0.3 + 0.65*u_d)
  elif t < 48.2:
   dumpster(13.5, -9.5, 0.95)
   u_in = q(45.2, 48.0)
   person(lerp(4.8, 6.2, u_in), -2.5, 21, -pi/2, walking=u_in<0.9, step=t*6, hold='clipboard')
   person(9.2, -2.2, 4, pi*.7, reach=.25*sin(t*4), hold='tool')
  else:
   u_v1 = q(48.0, 50.5); u_v2 = q(49.5, 52.0)
   van(lerp(22, 12.2, u_v1), -14.2, 0, W, B)
   van(lerp(-10, 4.2, u_v2), -15.5, pi, 0xebe6da, R)
   framed_house(8, 0, q(49.2, 58.2))
   u_w = q(50.0, 58.5)
   person(lerp(4.8, 6.4, u_w), -5.6, 21, pi, walking=u_w<0.85, step=t*6, hold='clipboard')
   person(lerp(11.2, 9.6, u_w), -5.6, 20, pi*.85, walking=u_w<0.85, step=t*6+1, hold='tool')

 # 00:59.14 - 01:11.84: Diagrammatic — Rebuild Cost vs Selling Price
 elif t < 71.84:
  use_3d = False; overlays.append(('d_rebuild_vs_price',))

 # === ACT 2: HAILSTORM SURGE, REINSURANCE & PULLBACK (01:11.84 - 02:41.70) ===
 # 01:11.84 - 01:23.66: 3D Hailstorm hammering town roofs (grounded hail pellets, ZERO floating tarps!)
 elif t < 83.66:
  shot(71.84, 83.66, (28,-44,18), (12,-38,14), (0,0,2.5), (0,0,2.5), 48, 38)
  street(storm_after=(t >= 80.2))
  box(0, 15, 22, 140, 60, 2.0, 0x3b4856)
  if t >= 78.5:
   for i in range(42):
    hx = -32 + (i * 7.3) % 64; hy = -14 + ((i * 5.7) % 24)
    hz = 16.0 - ((t * 28.0 + i * 2.7) % 16.0)
    box(hx, hy, hz, .11, .11, .75, 0xe8f2f8, 0, .25)
  overlays.append(('storm_tint', 0.28 * q(77.5, 80.0)))

 # 01:23.66 - 01:40.56: Morning after — homeowners calling, upgraded LUMBER supply yard & vans
 elif t < 100.56:
  if t < 89.34:
   shot(83.66, 89.34, (18,-30,10), (4,-26,8.5), (0,-2,2), (0,-2,2), 34, 28)
   street(storm_after=True)
   person(-9.5, -6.5, 2, .1, hold='phone')
   person(6.5, -6.5, 1, -.1, hold='phone')
   person(22.0, -6.5, 26, .2, hold='phone')
  elif t < 95.3:
   shot(89.34, 95.3, (22,-28,13), (12,-24,11), (0,-2,1.8), (0,-2,1.8), 32, 28)
   lawn(0, 0, 80, 60); pavement(0, -10, 70, 8, .01, 0x58646d); pavement(0, 2, 36, 15, .02, 0xcac8b7)
   # Upgraded LUMBER warehouse with pitched metal roof, loading bay overhang & roll-up door!
   box(-10, 6, 2.4, 12.5, 7.2, 4.8, 0x62737e)
   roof(-10, 6, 13.4, 8.2, 4.8, 1.8, 0x3b4952)
   box(-10, 2.34, 1.65, 4.2, .12, 3.3, 0x9aa4ab) # roll-up bay door
   for gz in (0.6, 1.2, 1.8, 2.4, 3.0): box(-10, 2.26, gz, 4.1, .04, .05, 0x6c767d)
   box(-10, 1.4, 3.5, 12.5, 2.2, .18, 0x455866) # loading awning overhang
   for px in (-15.5, -4.5): cyl(px, 0.5, 1.75, .14, .14, 3.5, 0x3b4952)
   box(-10, 2.34, 4.25, 6.2, .10, .82, N); text3d('LUMBER', -10, 2.26, 4.25, px=0.125, col=W)
   # Depleting lumber stacks
   rem = max(0, int(6 * (1.0 - q(92.0, 95.1))))
   for i in range(rem):
    for j in range(3): box(-1.5 + i*2.2, 2, .22+j*.22, 1.8, 3.6, .18, WOOD)
   van(lerp(-24, -4, q(89.5, 92.8)), -10.5, pi, W, R)
   van(lerp(-32, -11, q(90.2, 94.0)), -10.5, pi, 0xebe6da, Y)
   van(lerp(24, 9, q(90.0, 93.5)), -7.5, 0, W, B)
   person(4, -2, 4, -.4, hold='clipboard'); person(6.5, -2.5, 25, .4, hold='tool')
  else:
   shot(95.3, 100.56, (16,-24,10), (10,-21,8.5), (8,-2,2), (8,-2,2), 26, 22)
   street(storm_after=True)
   van(13.5, -14.8, 0, W, R)
   ladder(10.8, -4.4, 3.8, 0)
   person(6.0, -6.4, 1, .2, hold='phone'); person(9.2, -6.4, 4, -.5, hold='clipboard')

 # 01:40.56 - 01:53.00: Insurance Underwriter (role=10) swamped by growing claim stacks
 elif t < 113.00:
  shot(100.56, 113.0, (-3.8,-4.8,4.0), (-2.2,-4.0,3.5), (0,.6,1.0), (0,.6,1.0), 7.8, 7.0, True)
  office(0.0); person(-.2, 1.65, 10, 0, hold='redpaper')
  n_stacks = int(lerp(2, 16, q(101.0, 107.0)))
  for i in range(n_stacks):
   sx = -1.25 + (i % 4) * 0.42; sy = 0.45 + ((i // 4) % 2) * 0.38; sz = 0.90 + (i // 8) * 0.24
   box(sx, sy, sz, .34, .42, .20, 0xfae6e3 if i%2==0 else W)

 # 01:53.00 - 02:13.29: Diagrammatic — Reinsurance Flow & Catastrophe Spillover
 elif t < 133.29:
  use_3d = False; overlays.append(('d_reinsurance',))

 # 02:13.29 - 02:32.18: Neat well-kept house -> Wide regional risk pull-out
 elif t < 152.18:
  if t < 140.64:
   shot(133.29, 140.64, (16,-20,7.5), (12,-17,6.2), (8,-2,2.2), (8,-2,2.2), 18, 16)
   street(); person(5.5, -5.8, 1, .2, hold='tool')
  else:
   shot(140.64, 152.18, (18,-26,14), (42,-58,42), (0,0,2), (0,0,2), 34, 86)
   street(); overlays.append(('risk_rings', q(141.5, 150.5)))

 # 02:32.18 - 02:41.70: Insurer desk stamping NON-RENEWAL (upper-right badge, NEVER covers face!)
 elif t < 161.70:
  shot(152.18, 161.70, (-3.6,-4.6,3.8), (-2.4,-4.0,3.5), (0,.6,1.0), (0,.6,1.0), 7.4, 6.8, True)
  office(0.0); person(-.1, 1.65, 10, 0, reach=.4*sin(pi*q(154.0, 159.0)))
  if t >= 158.0: overlays.append(('stamp_corner', 'NON-RENEWAL', R))

 # === ACT 3: MORTGAGE COLLATERAL & FORCE-PLACED INSURANCE (02:41.70 - 03:30.88) ===
 # 02:41.70 - 02:58.72: Bank loan officer & badly damaged uninsured house (boarded windows + clean scorched rubble, ZERO floating cones/tarps!)
 elif t < 178.72:
  if t < 173.3:
   shot(161.70, 173.3, (2.6,-4.6,4.2), (1.6,-4.0,3.8), (0,.4,.9), (0,.4,.9), 7.6, 7.0, True)
   office(0.0); person(.4, 1.65, 5, 0, hold='paper'); person(-1.2, -.65, 1, pi)
  else:
   shot(173.3, 178.72, (16,-22,9.5), (12,-19,8.0), (8,-1,2.0), (8,-1,2.0), 21, 18)
   street(storm_after=True)
   # Boarded-up windows flush against front facade + dark scorch on driveway & scattered debris!
   for wx, wz in [(5.4, 1.45), (5.4, 3.15), (7.6, 1.45)]:
    box(wx, -4.18, wz, 1.35, .08, .22, WOOD, 0, .18)
    box(wx, -4.18, wz, 1.35, .08, .22, WOOD, 0, -.18)
   box(8.8, -4.2, .12, 3.6, 2.2, .05, 0x3b3835)
   scattered_debris(8.5, -5.8, 0.55)
   # Thin rising smoke wisp from damaged roof interior
   for i in range(4):
    ph = (t * 0.45 + i * 0.25) % 1.0
    ell(6.2 + sin(t+i)*.3, -1.5, 4.6 + ph*3.8, .35+ph*.4, .35+ph*.4, .22+ph*.15, 0x8f98a0)

 # 02:58.72 - 03:23.65: Diagrammatic — Force-Placed Insurance (clean full-width animated reveal!)
 elif t < 203.65:
  use_3d = False; overlays.append(('d_force_placed',))

 # 03:23.65 - 03:30.88: Back to our family keeping their renewed policy (+$1,200/yr)
 elif t < 210.88:
  shot(203.65, 210.88, (-3.0,-5.4,3.5), (-2.2,-4.8,3.2), (-.2,1.0,1.0), (-.2,1.0,1.0), 7.6, 7.0, True)
  room(); person(-1.5, .5, 1, .2, hold='paper'); person(.3, .6, 0, -.25)
  if t >= 207.5: overlays.append(('corner_stat', 1050, 108, 'INSURANCE RENEWAL', '+$1,200 / yr', R))

 # === ACT 4: THE ESCROW SHORTAGE SHOCK (03:30.88 - 05:49.41) ===
 elif t < 229.18:
  use_3d = False; overlays.append(('d_expected_2250',))
 elif t < 239.60:
  shot(229.18, 239.60, (-2.8,-5.0,3.4), (-2.0,-4.4,3.1), (-.2,1.0,1.0), (-.2,1.0,1.0), 7.2, 6.4, True)
  room(); person(.2, .55, 0, -.2, hold='redpaper'); person(-1.3, .55, 1, .3, reach=.3*q(233.0, 236.0))
  if t >= 233.4: overlays.append(('corner_stat', 1045, 108, 'MORTGAGE STATEMENT', '$2,500 / mo', R))
 elif t < 296.25:
  use_3d = False; overlays.append(('d_escrow_tank',))
 elif t < 333.87:
  use_3d = False; overlays.append(('d_double_hit',))
 elif t < 349.41:
  use_3d = False; overlays.append(('d_after_catchup',))

 # === ACT 5: HIDDEN REPAIRS, RENTING vs OWNING & EQUITY (05:49.41 - 06:50.00) ===
 # 05:49.41 - 06:14.14: Detailed water heater + organic puddle + clean scaffolding roof crew (ZERO diving-board slab!)
 elif t < 374.14:
  if t < 358.41:
   shot(349.41, 358.41, (4.2,-5.6,3.8), (3.0,-4.8,3.4), (-.2,1.1,1.1), (-.2,1.1,1.1), 7.4, 6.6, True)
   room(empty=True, utility=True)
   # Detailed water heater: tank + top exhaust flue + copper inlet/outlet pipes + brass valve
   cyl(-2.6, 2.7, .95, .52, .52, 1.90, 0xd9d9c8)
   cyl(-2.6, 2.7, 2.45, .14, .14, 1.10, 0x8f9aa3) # vent flue to ceiling
   for dx in (-0.28, 0.28):
    cyl(-2.6+dx, 2.7, 2.15, .045, .045, .55, 0xb87344) # copper water pipes
   box(-2.05, 2.7, .55, .18, .12, .12, 0xd4a442) # drain/relief valve
   # Multi-lobe organic expanding water puddle (NOT a rectangular doormat!)
   pu = q(354.2, 358.0)
   ell(-2.3, 2.1, .02, 0.9 + 0.8*pu, 0.65 + 0.55*pu, .025, 0x5aa4c9)
   ell(-1.6, 1.7, .02, 0.6 + 0.6*pu, 0.45 + 0.45*pu, .025, 0x6cb4d6)
   ell(-2.9, 1.6, .02, 0.5 + 0.4*pu, 0.40 + 0.35*pu, .025, 0x5aa4c9)
   person(.3, 1.5, 1, -.3, hold='phone')
   if t >= 356.0:
    u_pl = q(356.0, 358.2)
    person(lerp(2.6, 1.4, u_pl), lerp(0.5, 1.1, u_pl), 24, pi*.7, True, step=t*7, hold='tool')
  else:
   # Grounded scaffolding + leaning ladder + shingle bundles next to roofing van (ZERO mesh clipping!)
   shot(358.41, 374.14, (18,-23,11), (13,-20,9.5), (8,-3.5,2.2), (8,-3.5,2.2), 22, 19)
   street()
   van(13.8, -14.8, 0, W, Y)
   scaffold(7.2, -5.0, 4.4, 2.55)
   ladder(10.6, -4.6, 3.8, 0)
   # Shingle bundles stacked neatly on driveway
   for i in range(3):
    for j in range(3): box(11.6 + i*.65, -7.8, .12 + j*.16, .55, .95, .14, 0x454e56)
   # Roofer 1 standing cleanly on the scaffolding platform; Roofer 2 carrying tools by the ladder!
   person(6.8, -5.0, 4, pi, z=2.60, reach=.35*sin(t*5), hold='tool')
   person(9.8, -6.2, 25, pi*.85, reach=.25*sin(t*4+1), hold='clipboard')

 # 06:14.14 - 06:37.86: Renter & Landlord at Apartment Building vs Homeowner
 elif t < 397.86:
  if t < 394.43:
   shot(374.14, 394.43, (22,-32,14), (14,-26,11), (0,0,3.5), (0,0,3.5), 34, 28)
   lawn(0, 0, 80, 60); pavement(0, -10, 70, 5, .015, 0xcac8b7); pavement(0, -15, 75, 6, .01, 0x58646d)
   box(0, 1, 4.5, 20, 10, 9.0, 0xa86c58); box(0, 1, 9.2, 20.6, 10.6, .45, 0x455866)
   for wx in [-7, -3.5, 0, 3.5, 7]:
    for wz in [2.0, 4.6, 7.2]:
     if wx == 0 and wz == 2.0: continue
     box(wx, -4.05, wz, 2.1, .08, 1.4, 0x7cb0c4); box(wx, -4.09, wz, 2.2, .04, .09, W)
   box(0, -4.08, 1.5, 2.8, .12, 3.0, N)
   box(0, -4.18, 3.35, 6.4, .12, .72, W); text3d('APARTMENTS', 0, -4.26, 3.35, px=0.10, col=N)
   for x in (-14, 14): tree(x, 0, 1.6)
   person(-4.2, -7.8, 22, .1, hold='paper')
   if t >= 386.8:
    van(lerp(24, 9.5, q(386.8, 390.5)), -14.8, 0, W, B)
    person(4.5, -7.8, 23, -.4, hold='clipboard')
    person(7.2, -8.2, 24, .6, hold='tool')
  else:
   shot(394.43, 397.86, (15,-21,7.5), (12,-18,6.2), (8,-2,2.0), (8,-2,2.0), 18, 16)
   street(); person(5.6, -5.8, 1, .15, hold='tool'); person(7.2, -5.8, 0, -.2, hold='paper')

 # 06:37.86 - 06:50.00: Diagrammatic — Decades of Home Equity (pill cleanly clear of bars!)
 elif t < 410.00:
  use_3d = False; overlays.append(('d_equity_wealth',))

 # === ACT 6: 30 YEARS LATER & FINAL WORD "ESTIMATED." (06:50.00 - 07:43.00) ===
 elif t < 425.69:
  shot(410.0, 425.69, (-3.2,-5.6,3.6), (-2.0,-4.8,3.2), (-.2,1.0,1.0), (-.2,1.0,1.0), 7.6, 6.8, True)
  room()
  person(-1.4, .5, 31, .2, hold='paper')
  person(.3, .6, 30, -.25, reach=.2*sin(pi*q(412, 422)))
  if t >= 413.8: overlays.append(('corner_stat', 1045, 108, '30 YEARS LATER', 'MORTGAGE PAID ✓', G))
  if t >= 419.8: overlays.append(('corner_stat', 1045, 224, 'PRINCIPAL & INTEREST', '$0 / mo', G))

 elif t < 436.80:
  shot(425.69, 436.80, (15,-20,5.5), (11,-17,4.5), (6,-7.0,1.2), (6,-7.0,1.2), 13.5, 11.0)
  street()
  u = q(426.0, 435.0)
  person(lerp(5.4, 6.2, u), lerp(-9.2, -5.8, u), 31, pi, walking=u<0.95, hold='redpaper', step=(t-426.0)*5.2)

 # 07:16.80 - 07:22.16: Aged wife standing cleanly in front of filing cabinet (zero wall clipping!)
 elif t < 442.16:
  shot(436.80, 442.16, (-3.2,-5.0,3.8), (-2.2,-4.2,3.4), (-2.6,2.0,1.1), (-2.6,2.0,1.1), 7.2, 6.2, True)
  office(1.4, cab_left=False)
  # Standalone filing cabinet pulled cleanly away from left wall, facing -Y
  box(-3.0, 2.7, .95, 1.2, .75, 1.9, 0x8c9c99)
  for z in (.42, 1.57):
   box(-3.0, 2.30, z, .94, .07, .44, 0xadb7ae); box(-3.0, 2.25, z, .32, .04, .045, N)
  u_dr = q(437.2, 439.2)
  box(-3.0, 2.25 - .52*u_dr, 1.0, .94, .65, .42, 0xadb7ae) # open middle drawer facing -Y
  person(-3.0, 1.05, 30, pi, hold='paper' if t >= 439.0 else None, reach=.4*u_dr)

 else:
  use_3d = False
  overlays.append(('d_loan_estimate_finale',))

# ---------- 2D Overlay & Diagrammatic Renderer ----------
def overlay(o):
 k = o[0]

 if k == 'storm_tint':
  rect(0, 0, 1280, 720, 0x101c28, o[1])

 elif k == 'label':
  _, p, a, co, al = o; x, y = pxy(p)
  if al <= 0.02 or x < -80 or x > 1360 or y < 12 or y > 610: return
  c.set_font_size(18); w = min(440, c.text_extents(a).width + 28)
  rrect(x - w/2, y - 16, w, 32, 16, W, 0.96 * al, co if al > 0.5 else None, 1.6)
  c.set_font_size(18); v = str(a); ext = c.text_extents(v)
  if ext.width > w - 14 and ext.width > 1:
   c.set_font_size(18 * (w - 14) / ext.width); ext = c.text_extents(v)
  c.set_source_rgba(*color(co), al)
  c.move_to(x - ext.width/2 - ext.x_bearing, y - ext.height/2 - ext.y_bearing)
  c.show_text(v); c.new_path()

 elif k == 'corner_stat':
  _, x, y, lbl, val, co = o; w, h = 340, 100
  rrect(x - w/2 + 4, y - h/2 + 6, w, h, 12, N, 0.16); rrect(x - w/2, y - h/2, w, h, 12, W, 0.97, co, 2.2)
  rrect(x - w/2, y - h/2, w, 30, 10, co); rect(x - w/2, y - h/2 + 20, w, 10, co)
  text(lbl, x, y - h/2 + 15, 15, W, w - 16); text(val, x, y + 14, 34, co, w - 20)

 elif k == 'stamp_corner':
  # Upper-right stamp cleanly clear of underwriter's face!
  _, txt, co = o
  rrect(835, 62, 385, 88, 12, W, 0.96, co, 5.0)
  text(txt, 1027, 106, 36, co)

 elif k == 'risk_rings':
  u = o[1]
  for r0, al in [(120, 0.18), (220, 0.14), (330, 0.10)]:
   rr = r0 * u
   if rr > 5:
    c.set_source_rgba(*color(R), al); c.arc(640, 340, rr, 0, 2*pi); c.fill()
    c.set_source_rgba(*color(R), 0.55); c.set_line_width(2.5); c.arc(640, 340, rr, 0, 2*pi); c.stroke()

 elif k == 'd_rebuild_vs_price':
  cream_stage(); rrect(140, 110, 1000, 485, 16, 0xffffff, 0.97, GRID, 2.0)
  rrect(210, 142, 20, 20, 4, R); text('Rebuild Cost (Lumber + Labor)', 240, 152, 20, R, 340, 'left')
  rrect(640, 142, 20, 20, 4, B); text('Selling Price', 670, 152, 20, B, 200, 'left')
  x0, y_top, y_bot = 210, 200, 525
  for i in range(5): line(x0, y_top+(y_bot-y_top)*i/4, 1075, y_top+(y_bot-y_top)*i/4, GRID, 1.2)
  u = q(59.5, 70.0)
  pts_r = [(x0 + i*140, y_bot - 90 - i*i*6.5) for i in range(7)]
  pts_b = [(x0 + i*140, y_bot - 140 - sin(i)*6) for i in range(7)]
  n_seg = max(1, int(u * 6))
  for i in range(n_seg): line(*pts_r[i], *pts_r[i+1], R, 6.0); line(*pts_b[i], *pts_b[i+1], B, 5.0)
  for i in range(n_seg+1):
   rrect(pts_r[i][0]-7, pts_r[i][1]-7, 14, 14, 7, R); rrect(pts_b[i][0]-6, pts_b[i][1]-6, 12, 12, 6, B)

 elif k == 'd_reinsurance':
  cream_stage()
  rrect(110, 145, 250, 125, 14, 0xffffff, 0.98, G, 2.5); text('HOMEOWNER', 235, 195, 22, G); text('Pays premium', 235, 232, 17, INK)
  rrect(515, 145, 250, 125, 14, 0xffffff, 0.98, B, 2.5); text('INSURER', 640, 195, 22, B); text('Covers normal losses', 640, 232, 16, INK)
  rrect(920, 145, 250, 125, 14, 0xffffff, 0.98, R, 2.5); text('REINSURER', 1045, 195, 22, R); text('Covers major storms', 1045, 232, 16, INK)
  line(368, 207, 508, 207, G, 4.5)
  if t >= 115.0: line(773, 207, 912, 207, R, 4.5*q(115.0, 117.0))
  rrect(160, 330, 960, 210, 16, 0xffffff, 0.97, GRID, 2.0); text('STORM LOSS THRESHOLD', 640, 368, 20, N)
  bx, by, bw, bh = 220, 410, 840, 62; rrect(bx, by, bw, bh, 10, W2)
  u_loss = q(116.5, 123.5); rrect(bx, by, min(bw*0.58, bw*0.92*u_loss), bh, 10, B)
  if u_loss > 0.62: rrect(bx + bw*0.58 + 4, by, (bw*0.34) * q(119.5, 122.5), bh, 10, R)
  line(bx + bw*0.58, by - 14, bx + bw*0.58, by + bh + 14, N, 3.0)
  text('Insurer pays', bx + bw*0.29, by + bh + 32, 18, B)
  if t >= 119.5: text('Reinsurer covers excess', bx + bw*0.77, by + bh + 32, 18, R)
  if t >= 126.0: pill('HIGHER REINSURANCE COST  →  HIGHER HOMEOWNER PREMIUMS', 640, 585, R, W, 19, 26, 40)

 elif k == 'd_force_placed':
  cream_stage()
  rrect(120, 130, 480, 420, 16, 0xffffff, 0.98, G, 2.5); text('STANDARD POLICY', 360, 180, 24, G)
  rrect(180, 240, 360, 56, 8, G); text('Lower Cost', 360, 268, 24, W)
  text('✓ Covers House Structure', 360, 355, 21, N); text('✓ Covers Your Belongings', 360, 405, 21, N); text('✓ Personal Liability', 360, 455, 21, N)
  if t >= 193.5:
   # Snappy 1.2s full-width reveal right when narrator says "force-placed insurance" (no awkward stubby sliver!)
   u = q(193.5, 195.2)
   rrect(680, 130, 480, 420, 16, 0xffffff, 0.98, R, 3.0); text('FORCE-PLACED INSURANCE', 920, 180, 23, R)
   rrect(740, 240, 360*u, 56, 8, R)
   if u > 0.65: text('MUCH HIGHER COST', 920, 268, 22, W)
   if t >= 196.8:
    text('✓ Protects Lender Only', 920, 355, 21, N)
    text('✗ Little / No Belongings Cover', 920, 405, 21, R)
    text('✗ Chosen by Lender', 920, 455, 21, R)

 elif k == 'd_expected_2250':
  cream_stage(); rrect(140, 135, 1000, 420, 16, 0xffffff, 0.97, GRID, 2.0)
  rrect(190, 190, 260, 115, 12, W2, 1.0, R, 2.0); text('EXTRA TAX', 320, 226, 17, INK); text('+$1,800/yr', 320, 268, 32, R); text('+', 482, 248, 42, N)
  rrect(515, 190, 260, 115, 12, W2, 1.0, R, 2.0); text('EXTRA INSURANCE', 645, 226, 17, INK); text('+$1,200/yr', 645, 268, 32, R); text('=', 808, 248, 42, N)
  rrect(840, 190, 250, 115, 12, R); text('ANNUAL JUMP', 965, 226, 17, W); text('+$3,000/yr', 965, 268, 32, W)
  if t >= 218.0: text('÷ 12 months  =  +$250 / mo', 640, 365, 30, R)
  if t >= 224.0: pill('$2,000  +  $250  =  EXPECTED  $2,250 / mo', 640, 465, N, W, 26, 34, 54)

 elif k == 'd_escrow_tank':
  cream_stage()
  rrect(110, 185, 265, 145, 14, 0xffffff, 0.98, G, 2.5); text('MONTHLY INFLOW', 242, 228, 17, INK); text('+$400 / mo', 242, 276, 36, G)
  if t >= 265.0: text('$4,800 / year', 242, 308, 18, G)
  line(382, 258, 475, 258, G, 5.0)
  tx, ty, tw, th = 480, 130, 320, 380; rrect(tx, ty, tw, th, 16, 0xffffff, 0.98, N, 3.0); text('ESCROW ACCOUNT', tx + tw/2, ty + 28, 20, N)
  zero_y = ty + 245
  if t < 275.0:
   fill_lvl = 0.65 * q(242.0, 260.0) - 0.15 * abs(sin(t*1.2)); fh = max(10, 160 * fill_lvl)
   rrect(tx + 14, zero_y - fh, tw - 28, fh, 8, G, 0.85)
  else:
   drain = q(275.0, 290.0)
   if drain < 0.4: fh = 110 * (1.0 - drain/0.4); rrect(tx + 14, zero_y - fh, tw - 28, fh, 8, G, 0.85)
   else: sh = 115 * cl((drain - 0.4) / 0.6); rrect(tx + 14, zero_y, tw - 28, sh, 8, R, 0.88); text('-$3,000', tx + tw/2, zero_y + sh/2, 36, W)
  line(tx + 8, zero_y, tx + tw - 8, zero_y, N, 2.5); text('$0', tx - 24, zero_y, 18, INK)
  if t >= 262.0:
   rrect(905, 185, 265, 175, 14, 0xffffff, 0.98, R, 2.5); text('BILLS PAID OUT', 1037, 224, 17, INK)
   if t < 275.0: text('$3,600 Tax', 1037, 268, 22, N); text('$1,200 Ins.', 1037, 302, 22, N); text('= $4,800 / yr', 1037, 338, 20, G)
   else: text('$5,400 Tax', 1037, 268, 22, R); text('$2,400 Ins.', 1037, 302, 22, R); text('= $7,800 / yr', 1037, 338, 24, R)
   line(808, 258, 898, 258, R, 5.0)
  if t >= 291.5: pill('ESCROW SHORTAGE:  -$3,000', 640, 565, R, W, 26, 36, 50)

 elif k == 'd_double_hit':
  cream_stage(); text('NEW MONTHLY PAYMENT', 640, 125, 24, INK)
  bx, by, bw, bh = 140, 225, 1000, 95; rrect(bx, by, bw, bh, 12, W2, 1.0, GRID, 2.0)
  w1 = bw * 0.64; w2 = bw * 0.26; w3 = bw * 0.10
  rrect(bx, by, w1, bh, 10, B); text('$1,600', bx + w1/2, by + bh/2, 38, W); text('Original Loan (Rate Unchanged)', bx + w1/2, by + bh + 38, 20, B)
  if t >= 301.0:
   u2 = q(301.0, 304.0); rrect(bx + w1 + 3, by, (w2 - 3)*u2, bh, 10, G)
   if u2 > 0.4: text('$650', bx + w1 + w2/2, by + bh/2, 30, W)
   text('Future Tax+Ins', bx + w1 + w2/2, by + bh + 38, 18, G)
  if t >= 310.0:
   u3 = q(310.0, 315.0); rrect(bx + w1 + w2 + 6, by, (w3 - 6)*u3, bh, 10, R)
   if u3 > 0.5: text('$250', bx + w1 + w2 + w3/2, by + bh/2, 22, W)
   text('Shortage', bx + w1 + w2 + w3/2, by + bh + 38, 17, R)
  if t >= 328.0: pill('TOTAL:  $2,500 / MONTH', 640, 480, R, W, 32, 40, 58)

 elif k == 'd_after_catchup':
  cream_stage(); drop = q(336.0, 342.0)
  bx, by, bw, bh = 140, 235, 1000, 95
  w1 = bw * 0.64; w2 = bw * 0.26; w3 = bw * 0.10
  rrect(bx, by, w1, bh, 10, B); text('$1,600', bx + w1/2, by + bh/2, 38, W)
  rrect(bx + w1 + 3, by, w2 - 3, bh, 10, G); text('$650', bx + w1 + w2/2, by + bh/2, 30, W)
  if drop < 0.98: rrect(bx + w1 + w2 + 6, by - 55*drop, w3 - 6, bh*(1-drop), 10, R, 1.0 - drop)
  # Clean ticks ONLY above & below the bar (never slices through the "$650" text!)
  x_old = bx + bw * 0.80
  line(x_old, by - 36, x_old, by - 6, INK, 3.0)
  line(x_old, by + bh + 6, x_old, by + bh + 32, INK, 3.0)
  text('Old $2,000', x_old, by - 52, 18, INK)
  pill('$2,250 / MONTH' if t >= 341.0 else '$2,500 / MONTH', 640, 465, G if t >= 341.0 else R, W, 32, 40, 58)

 elif k == 'd_equity_wealth':
  cream_stage(); rrect(140, 110, 1000, 485, 16, 0xffffff, 0.97, GRID, 2.0)
  rrect(210, 142, 20, 20, 4, G); text('Home Value & Equity', 240, 152, 20, G, 260, 'left')
  rrect(560, 142, 20, 20, 4, R); text('Remaining Loan Balance', 590, 152, 20, R, 280, 'left')
  x0, y_top, y_bot = 210, 200, 530
  for i in range(5): line(x0, y_top+(y_bot-y_top)*i/4, 1075, y_top+(y_bot-y_top)*i/4, GRID, 1.2)
  u = q(398.0, 408.5)
  for i in range(10):
   if i / 9.0 > u + 0.05: continue
   cx = x0 + 35 + i * 88; hv = 150 + i * 19; hl = max(4, 145 * (1.0 - (i/9.0)**1.3))
   rrect(cx, y_bot - hv, 48, hv, 5, G, 0.85); rrect(cx, y_bot - hl, 48, hl, 5, R, 0.90)
  # Placed cleanly in open upper-left space — zero overlap with tallest right bars!
  if t >= 405.0: pill('EQUITY GROWS OVER DECADES', 415, 240, G, W, 20, 24, 40)

 elif k == 'd_loan_estimate_finale':
  cream_stage()
  u_scroll = q(451.5, 457.5); u_zoom = q(458.5, 461.4); sc = lerp(1.0, 2.05, u_zoom)
  c.save(); c.translate(640, 320); c.scale(sc, sc)
  c.translate(-640 - 210*u_zoom, -320 - 115*u_zoom + 45*(1-u_scroll))
  dx, dy, dw, dh = 230, 70, 820, 560
  rrect(dx + 6, dy + 8, dw, dh, 10, N, 0.16); rrect(dx, dy, dw, dh, 10, 0xffffff, 1.0, N, 2.5)
  rrect(dx, dy, dw, 66, 8, N); rect(dx, dy + 48, dw, 18, N)
  text('LOAN ESTIMATE', dx + 32, dy + 33, 28, W, 360, 'left'); text('30-YEAR FIXED MORTGAGE', dx + dw - 32, dy + 33, 18, W2, 320, 'right')
  hi_top = t >= 443.0 and t < 452.0
  for idx, (a, b, tag) in enumerate([('Loan Amount','$240,000','Fixed'),('Interest Rate','6.25%','Fixed'),('Monthly Principal & Interest','$1,600','Fixed')]):
   ry = dy + 88 + idx * 72
   if hi_top: rrect(dx + 22, ry, dw - 44, 58, 8, 0xe8f3ef)
   line(dx + 24, ry + 64, dx + dw - 24, ry + 64, GRID, 1.2)
   text(a, dx + 36, ry + 29, 21, N, 360, 'left'); text(b, dx + 560, ry + 29, 26, N, 160, 'right'); text(tag, dx + dw - 36, ry + 29, 19, G, 140, 'right')
  ry_e = dy + 330
  if t >= 452.5: rrect(dx + 22, ry_e - 8, dw - 44, 152, 10, 0xfdf1ef, 1.0, R, 2.0)
  text('Estimated Escrow (Taxes & Insurance)', dx + 36, ry_e + 24, 20, INK, 420, 'left'); text('$400', dx + 560, ry_e + 24, 24, INK, 160, 'right')
  line(dx + 32, ry_e + 56, dx + dw - 32, ry_e + 56, GRID, 1.5)
  text('Total Monthly Payment', dx + 36, ry_e + 98, 25, N, 360, 'left'); text('$2,000', dx + 560, ry_e + 98, 32, N, 160, 'right')
  text('Estimated', dx + dw - 36, ry_e + 98, 28 if t >= 458.0 else 22, R if t >= 458.0 else INK, 190, 'right')
  if t >= 460.4: line(dx + dw - 186, ry_e + 118, dx + dw - 186 + 154*q(460.4, 461.4), ry_e + 118, R, 4.5)
  c.restore()

def draw(T, w):
 global t, buf, WIDTH, HEIGHT, overlays, c, use_3d
 t = T; WIDTH = w; HEIGHT = w * 9 // 16
 buf = np.empty((HEIGHT, w), np.uint32)
 overlays = []
 scene()
 if use_3d: finish()
 else: buf.fill(0xfff8f3e8)
 surface = C.ImageSurface.create_for_data(buf, C.FORMAT_RGB24, w, HEIGHT)
 c = C.Context(surface); c.scale(w / 1280.0, w / 1280.0)
 c.select_font_face('DejaVu Sans', C.FONT_SLANT_NORMAL, C.FONT_WEIGHT_BOLD)
 for o in overlays: overlay(o)
 i = bisect.bisect_right(START, t) - 1
 if i >= 0 and t < 463:
  a, b, v = CAP[i]; c.set_font_size(27); ww = min(1170, c.text_extents(v).width + 48)
  c.set_source_rgba(.032, .075, .12, .94)
  x = 640 - ww/2; y = 646; r = 12
  for j, (xx, yy) in enumerate([(x+ww-r, y+r), (x+ww-r, y+54-r), (x+r, y+54-r), (x+r, y+r)]):
   c.arc(xx, yy, r, (j-1)*pi/2, j*pi/2)
  c.close_path(); c.fill(); text(v, 640, 673, 27, W, ww - 24)
 surface.flush(); return buf

if __name__ == '__main__':
 if sys.argv[1] == 'still':
  from PIL import Image
  for arg in sys.argv[2:]:
   a = draw(float(arg), 960)
   Image.fromarray(np.stack(((a>>16)&255, (a>>8)&255, a&255), 2).astype('uint8')).save('/tmp/p2v3_' + arg + '.jpg', quality=93)
 else:
  w, f, a, b = map(int, sys.argv[1:])
  for n in range(a, b): sys.stdout.buffer.write(draw(n / f, w).tobytes())
