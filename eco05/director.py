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

# ---------- 3D Architectural Block Lettering (True 3D Perspective on Buildings!) ----------
_FONT3D = {
 'A': ('010','101','111','101','101'),
 'B': ('110','101','110','101','110'),
 'C': ('011','100','100','100','011'),
 'D': ('110','101','101','101','110'),
 'E': ('111','100','110','100','111'),
 'F': ('111','100','110','100','100'),
 'G': ('011','100','101','101','011'),
 'H': ('101','101','111','101','101'),
 'I': ('111','010','010','010','111'),
 'K': ('101','101','110','101','101'),
 'L': ('100','100','100','100','111'),
 'M': ('101','111','111','101','101'),
 'N': ('101','111','111','111','101'),
 'O': ('010','101','101','101','010'),
 'P': ('110','101','110','100','100'),
 'R': ('110','101','110','101','101'),
 'S': ('011','100','010','001','110'),
 'T': ('111','010','010','010','010'),
 'U': ('101','101','101','101','111'),
 'Y': ('101','101','010','010','010'),
 ' ': ('00','00','00','00','00'),
}

def text3d(s, cx, y, cz, px=0.11, col=N):
 # Renders extruded 3D lettering facing -Y, centered at (cx, y, cz)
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

def tree(x, y, s=1):
 cyl(x, y, .95*s, .16*s, .16*s, 1.9*s, 0x876344)
 for a, b, z, rx, k in [(0,0,2.2,1.15,0x446f50),(-.5,.1,2.3,.78,0x668f51),(.47,.12,2.55,.8,0x5b884d),(0,-.26,2.93,.82,0x82a15d)]:
  ell(x+a*s, y+b*s, z*s, rx*s, rx*s, .92*rx*s, k)

def shrubs(x, y):
 for i in range(5): ell(x+.36*i, y, .25, .25, .28, .27, [0x66844b, 0x456a46][i%2])

def lawn(x, y, w, d): box(x, y, -.071, w, d, .1, 0x96b47b)
def pavement(x, y, w, d, z=.015, k=0xbfbeb2): box(x, y, z, w, d, .04, k)

def mailbox(x, y):
 box(x, y, .42, .09, .09, .84, 0x856848)
 box(x, y, .89, .34, .5, .26, N)
 box(x+.18, y, .94, .035, .2, .15, R)

def fence(x, y, w):
 for i in range(int(w/.65)+1): box(x-w/2+i*.65, y, .51, .09, .1, 1.02, 0xd6c8a8)
 for z in (.27, .72): box(x, y, z, w, .065, .11, 0xe1d1ae)

def parcel(x, kind='house', back=False):
 lawn(x, 2, 15.8, 22)
 pavement(x+4, -6.4, 4.1, 7.1)
 pavement(x-2, -5.7, 1.1, 6)
 mesh(kind, x, 0, 0, 1 if kind=='house' else 1.35)
 shrubs(x-5, -4.3)
 mailbox(x-2.8, -9.8)
 tree(x-6.6, 6, 1.45); tree(x+6.7, -7.2, .94)
 if back:
  fence(x, 11.7, 15.8)
  pavement(x+2, 6.8, 4.1, 3, .02, 0xc5b096)
  for dx in (-1, 1): box(x+2+dx*.65, 6.8, .36, .42, .42, .72, 0xb87e48)
  box(x+2, 6.8, .77, 1.55, .76, .1, WOOD)

def street(others=True, back=False):
 box(0, -24, -.10, 200, 104, .10, 0x92b47b)
 pavement(0, -12, 145, 3, .025, 0xcac8b7)
 pavement(0, -17, 145, 7, .01, 0x58646d)
 pavement(0, -21.2, 145, 1.2, .025, 0xcac8b7)
 for j in range(-16, 17): pavement(j*4, -17, 2, .095, .045, 0xf2e7cb)
 parcel(-8, back=back); parcel(8, back=back)
 if others:
  for x in (-40, -24, 24, 40): parcel(x, 'neighbor', back)
  for i in range(16): tree(-62+i*8.2, 19+(i%3)*2, 1.3+.18*(i%4))

def local_box(origin, yaw, p, d, k, pitch=0):
 x, y, z = origin; u, v, w = p
 box(x+cos(yaw)*u-sin(yaw)*v, y+sin(yaw)*u+cos(yaw)*v, z+w, *d, k, yaw, pitch)

# ---------- Full Unique Character Roster (20 distinct characters, zero recycling!) ----------
# Format: (hair, skin, top, bottom, female, accessory)
# accessory: None, 'tie_red', 'tie_blue', 'tie_gold', 'hardhat', 'cap_blue', 'backpack_b', 'backpack_r', 'glasses'
ROSTER = {
 # Main Present-Day Characters (ONLY used in their own story scenes!)
 0:  (0x563326, 0xeab480, 0xc85a48, 0x9e3f33, True,  None),         # Main Wife (coral dress, brown long hair)
 1:  (0x42352b, 0xe0a576, 0x2867a0, 0x29394a, False, None),         # Main Husband (blue shirt, dark pants)
 2:  (0xb6aea2, 0xe3ba89, 0x397a6b, 0x3c454a, False, None),         # Parcel 101 Older Neighbor (green sweater, grey hair)

 # Distinct Officials & Professionals
 3:  (0x2a201a, 0xc6885b, 0x26384d, 0x1d2936, False, 'tie_red'),    # Real Estate Agent (navy suit, red tie)
 4:  (0x5c3c26, 0xe3ab79, 0xdb8830, 0x354759, False, 'hardhat'),    # Construction Worker (orange vest, yellow hard hat)
 5:  (0x1f1b18, 0x8d5534, 0x475059, 0x2a3036, False, 'tie_blue'),   # Bank Loan Officer (charcoal suit, blue tie)
 6:  (0x7c5334, 0xf0c299, 0x5c7352, 0x3b4238, True,  'glasses'),    # County Clerk (female, olive blouse, glasses)
 7:  (0x3a2e25, 0xd49b6a, 0x36495c, 0x232d38, False, 'tie_gold'),   # County Tax Official 1 (slate suit, gold tie)
 8:  (0x241c19, 0xa86f46, 0x73495c, 0x3d2a33, True,  None),         # County Tax Official 2 (female, plum blazer)
 9:  (0x4a3b2c, 0xdca070, 0x5d6e78, 0x2f3b42, False, 'cap_blue'),   # Electrical Inspector (grey utility uniform, blue cap)
 10: (0x1c1816, 0x7a482c, 0x6b2f38, 0x292528, False, 'tie_gold'),   # Insurance Underwriter (burgundy suit, dark skin)

 # 1994 Michigan Public School Characters (completely separate from main couple!)
 11: (0xc99a4a, 0xf2c8a2, 0x2f7d7a, 0x264454, True,  None),         # 1994 School Teacher (blonde hair, teal blouse, navy skirt)
 12: (0x38281d, 0xe0a878, 0xd99b26, 0x2d4a6e, False, 'backpack_b'), # 1994 Student Boy (mustard hoodie, blue backpack)
 13: (0x211915, 0xb87b52, 0x7d4c8c, 0x3e2d4a, True,  'backpack_r'), # 1994 Student Girl (purple top, red backpack)

 # 1994 Proposal A Polling Station Voters (completely separate from main couple/neighbor!)
 14: (0x3d2b1f, 0xd9a173, 0x9c7a4c, 0x364452, False, None),         # 1994 Voter Man (tan jacket, jeans, brown hair)
 15: (0x1e1815, 0x965e3c, 0x5b6fa6, 0x2f3b5c, True,  None),         # 1994 Voter Woman (periwinkle dress, black hair)
 16: (0xd6d2c9, 0xe8bc92, 0x8c5a6c, 0x45353d, True,  'glasses'),    # 1994 Poll Worker (silver hair, mauve top, glasses)

 # 20-Years-Ago / Retired Example Homeowner & Background Buyers
 17: (0xd8d5cc, 0xe5b98e, 0x7d583c, 0x3d3832, False, 'glasses'),    # Illustrative Retired Homeowner (white hair, brown sweater)
 18: (0x8c4a27, 0xf0c49e, 0x4e855e, 0x2c4235, True,  None),         # Background Buyer Woman (auburn hair, sage dress)
 19: (0x26211e, 0xc78b5e, 0xb56738, 0x2b3642, False, None),         # Background Buyer Man (rust jacket, dark hair)
}

def person(x, y, role=1, yaw=0, walking=False, hold=None, step=0, z=0, mood=0, reach=0, scale=1):
 hair, skin, top, bottom, female, acc = ROSTER[role]
 o = (x, y, z); s = scale
 def part(p, d, k, pitch=0):
  local_box(o, yaw, tuple(a*s for a in p), tuple(a*s for a in d), k, pitch)
 leg = step if walking else 0
 if female:
  for i in [-1, 1]:
   ang = i*.30*sin(leg) if walking else 0
   dy = .18*sin(ang)
   lift = max(0, .06*i*cos(leg)) if walking else 0
   part((i*.10, dy/2, .26+lift/2), (.13, .14, .34), skin, -ang)
   part((i*.10, dy-.04, .07+lift), (.17, .26, .13), 0x2e2629)
  part((0, 0, .50), (.56, .38, .22), bottom)
  part((0, 0, .68), (.50, .34, .24), bottom)
  part((0, 0, .99), (.44, .28, .44), top)
  part((0, -.148, 1.13), (.14, .02, .12), skin)
  part((0, 0, 1.26), (.14, .15, .12), skin)
  part((0, 0, 1.50), (.42, .37, .41), skin)
  part((0, .01, 1.72), (.47, .43, .13), hair)
  part((0, .20, 1.36), (.48, .15, .64), hair)
  for i in [-1, 1]:
   part((i*.22, .03, 1.44), (.11, .30, .48), hair)
   part((i*.095, -.192, 1.515), (.042, .014, .065), N)
   part((i*.095, -.195, 1.585), (.080, .014, .020), hair)
  part((0, -.205, 1.435), (.095, .018, .024), 0xb54848)
  for i in [-1, 1]:
   if hold:
    part((i*.27, -.07, .98), (.12, .14, .33), top, -.55)
    part((i*.20, -.28, .93), (.12, .29, .12), skin)
    part((i*.20, -.43, .93), (.13, .12, .13), skin)
   else:
    a = i*.28*sin(leg) if walking else -reach*.8
    part((i*.28, .13*sin(a), .98), (.12, .14, .34), top, a)
    part((i*.28, .26*sin(a), .76), (.12, .14, .18), skin)
 else:
  for i in [-1, 1]:
   ang = i*.32*sin(leg) if walking else 0
   dy = .20*sin(ang)
   lift = max(0, .07*i*cos(leg)) if walking else 0
   part((i*.115, dy/2, .40+lift/2), (.20, .22, .62), bottom, -ang)
   part((i*.115, dy-.053, .085+lift), (.23, .35, .16), 0x202c35)
  part((0, 0, .995), (.52, .32, .46), top)
  part((0, -.171, 1.03), (.055, .025, .40), 0xe5dac6)
  if acc == 'tie_red': part((0, -.188, 1.09), (.075, .023, .30), R)
  elif acc == 'tie_blue': part((0, -.188, 1.09), (.075, .023, .30), B)
  elif acc == 'tie_gold': part((0, -.188, 1.09), (.075, .023, .30), Y)
  part((0, 0, 1.27), (.16, .17, .12), skin)
  part((0, 0, 1.52), (.45, .39, .43), skin)
  part((0, .025, 1.74), (.48, .42, .12), hair)
  part((-.166, -.015, 1.65), (.13, .43, .13), hair)
  if acc == 'hardhat':
   part((0, 0, 1.76), (.53, .48, .10), Y)
   part((0, -.02, 1.80), (.40, .36, .13), Y)
  elif acc == 'cap_blue':
   part((0, 0, 1.75), (.48, .44, .11), B)
   part((0, -.26, 1.71), (.44, .18, .05), B)
  for i in [-1, 1]:
   part((i*.106, -.202, 1.535), (.043, .014, .067), N)
   part((i*.105, -.205, 1.611), (.085, .014, .023), hair)
  part((0, -.217, 1.46), (.096, .018, .022), 0x8f5240)
  for i in [-1, 1]:
   if hold:
    part((i*.31, -.075, .99), (.14, .16, .35), top, -.55)
    part((i*.225, -.29, .94), (.14, .31, .14), top)
    part((i*.22, -.445, .94), (.155, .13, .15), skin)
   else:
    a = i*.30*sin(leg) if walking else -reach*.8
    part((i*.33, .14*sin(a), .99), (.15, .16, .38), top, a)
    part((i*.33, .28*sin(a), .77), (.15, .18, .17), skin)
 # Shared accessories (glasses, student backpacks)
 if acc == 'glasses':
  for i in [-1, 1]: part((i*.10, -.215, 1.525), (.12, .02, .08), 0x243440)
  part((0, -.215, 1.535), (.08, .02, .02), 0x243440)
 elif acc in ('backpack_b', 'backpack_r'):
  bp_col = B if acc == 'backpack_b' else R
  part((0, .24, .99), (.38, .20, .42), bp_col)
  part((0, .35, .90), (.30, .06, .18), W2)
 if hold == 'box':
  part((0, -.43, 1.045), (.49, .36, .38), 0xb8844e)
  part((0, -.43, 1.242), (.067, .365, .007), 0xe2b77a)
 elif hold == 'paper':
  part((0, -.44, 1.07), (.40, .026, .29), W, -.22)
 elif hold == 'redpaper':
  part((0, -.44, 1.07), (.42, .026, .30), 0xfae6e3, -.22)
  part((0, -.455, 1.18), (.36, .01, .06), R, -.22)
 elif hold == 'tool':
  part((0, -.46, 1.04), (.40, .11, .08), N)

def car(x, y, yaw=0, k=B):
 def carpart(p, d, col): local_box((x, y, 0), yaw, p, d, col)
 carpart((0,0,.53),(4.05,1.72,.62),k); carpart((.2,0,1.03),(2.35,1.48,.60),k)
 carpart((.19,0,1.13),(1.95,1.51,.37),0x92b8c4)
 carpart((.19,0,1.37),(2.05,1.54,.10),k); carpart((.1,0,1.13),(.12,1.54,.38),k)
 for dx in (-1.26, 1.26):
  for dy in (-.86, .86):
   X = x+cos(yaw)*dx-sin(yaw)*dy; Y0 = y+sin(yaw)*dx+cos(yaw)*dy
   cyl(X, Y0, .38, .37, .37, .24, N, 1)
   cyl(X, Y0+(.13 if dy>0 else -.13), .38, .22, .22, .025, 0xb5c5c6, 1)
 for dy in (-.55, .55):
  carpart((-2.04, dy, .64), (.07, .38, .18), 0xf7e6ae)
  carpart((2.04, dy, .65), (.07, .34, .14), R)

def school_bus(x, y):
 box(x, y, 1.35, 7.6, 2.25, 1.95, 0xf2b729)
 box(x-4.35, y, 1.00, 1.25, 1.95, 1.25, 0xf2b729)
 box(x, y, 2.38, 7.4, 2.15, .14, 0xe6a81e)
 box(x, y, 1.15, 7.66, 2.30, .16, 0x222930)
 for wx in [-2.7, -1.5, -0.3, 0.9, 2.1, 3.1]:
  box(x+wx, y, 1.72, .85, 2.29, .68, 0x3b5868)
 box(x-3.75, y, 1.72, .12, 2.05, .68, 0x5c8094)
 for dx in (-3.2, 2.2):
  for dy in (-1.12, 1.12):
   cyl(x+dx, y+dy, .45, .44, .44, .28, N, 1)
   cyl(x+dx, y+dy+(.15 if dy>0 else -.15), .45, .24, .24, .03, 0xb5c5c6, 1)
 for dy in (-.65, .65):
  box(x-4.99, y+dy, .82, .08, .32, .22, 0xf7e6ae)
  box(x-3.82, y+dy, 2.22, .08, .24, .18, R)

def truck(x, y, yaw=0, closed=True):
 mesh('truck', x, y, 0, 1, yaw)
 if closed: local_box((x, y, 0), yaw, (1.02, 0, 2.18), (3.15, 2.5, 2.2), 0xe3e2d3)

def roof(x, y, w, d, z, h, k):
 a=(x-w/2,y-d/2,z); b=(x+w/2,y-d/2,z); c0=(x+w/2,y+d/2,z); d0=(x-w/2,y+d/2,z)
 e=(x-w/2,y,z+h); f=(x+w/2,y,z+h)
 for v in [(a,b,f),(a,f,e),(d0,e,f),(d0,f,c0),(a,e,d0),(b,c0,f)]: triangle(*v, k)

def sofa(x, y, z0=0):
 box(x, y, z0+.43, 3.5, 1.11, .53, 0x507b7c)
 box(x, y+.44, z0+1.0, 3.5, .28, .97, 0x376768)
 for i in [-1, 1]: box(x+1.64*i, y, z0+.77, .32, 1.1, .57, 0x356369)
 for i in [-1, 0, 1]: box(x+i*.99, y-.1, z0+.72, .94, .8, .17, 0x6f9690)
 for i in [-1, 1]: box(x+i*1.30, y+.32, z0+1.03, .45, .25, .45, 0xd2a66c)

def desk(x, y, w=2.6):
 box(x, y, .81, w, 1.1, .12, WOOD)
 for a in (-1, 1):
  for b in (-1, 1): box(x+a*(w/2-.1), y+b*.43, .38, .13, .12, .76, 0x695b4c)

def laptop(x, y, z=.89, yaw=0):
 local_box((x,y,z), yaw, (0,0,.025), (.74,.48,.045), N)
 local_box((x,y,z), yaw, (0,.24,.26), (.74,.045,.47), N)
 local_box((x,y,z), yaw, (0,.21,.27), (.66,.01,.36), 0x6a9aaf)

def doc(x, y, z=0.9, k=W): box(x, y, z, .30, .43, .013, k)

def room(office=False, empty=False, utility=False, furnish_u=1.0, no_table=False):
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
 if not empty and not office and not utility and furnish_u > 0.01:
  dy = (1.0 - furnish_u) * 3.5
  sofa(0, 2.55 - dy)
  box(0, -.2 - dy*.6, .025, 4.9, 2.7, .024, 0xceb99b)
  if not no_table:
   box(0, -.2 - dy*.6, .48, 1.7, .85, .13, WOOD)
   for dx in (-.7, .7):
    for ddy in (-.30, .30): box(dx, -.2+ddy-dy*.6, .22, .08, .08, .44, 0x685346)
  box(4.1, 3.0-dy*.4, .67, 1.58, .69, 1.34, WOOD)
  ell(4.1, 3.0-dy*.4, 1.60, .32, .3, .40, 0x668054)

def office(desk_x=0.0):
 room(True)
 for x in [-4.4, 4.35]:
  box(x, 3.1, .95, 1.2, .75, 1.9, 0x8c9c99)
  for z in [.42, 1.0, 1.57]:
   box(x, 2.70, z, .94, .07, .44, 0xadb7ae)
   box(x, 2.65, z, .32, .04, .045, N)
 desk(desk_x, .7, 3.4); laptop(desk_x+.45, .8); doc(desk_x-.64, .5)

def plan_3d(x):
 box(x, 0, .14, 10, 7, .28, 0xd9bc8e)
 for u, v, a, b in [(0,3.45,10,.16),(-4.95,0,.16,7),(4.95,0,.16,7),(0,-3.45,10,.16),(-1.65,1.3,.13,4.3),(1.65,1.3,.13,4.3),(0,-.85,10,.13),(0,-2.18,.13,2.6)]:
  box(x+u, v, .64, a, b, 1.00, 0xf2ead8)
 for u in [-3.3, 0, 3.3]:
  box(x+u, 1.8, .53, 1.55, 2.12, .48, 0x7e9f9e)
  box(x+u, 2.51, .82, 1.35, .48, .16, W)
  box(x+u, 1.5, .81, 1.51, 1.08, .10, 0x556f8d)
 box(x-2.6, -2.2, .54, 2.3, .73, .48, 0x467577)
 box(x+2.6, -2.2, .95, 2.3, .7, 1.3, 0xb9b3aa)

def shop(x, y, w, d, h, name, awning_k=R):
 box(x, y, h/2, w, d, h, 0xd8c3a5)
 roof(x, y, w+.5, d+.5, h, 1.5, 0x4c5f6b)
 box(x, y-d/2-.45, min(2.3, h*.72), w-.3, .9, .18, awning_k, 0, .22)
 for i in range(3):
  box(x-w/2+1.7+i*3.2, y-d/2-.02, min(1.25, h*.42), 2.1, .05, min(1.8, h*.62), 0x456b80)
 box(x, y-d/2-.03, 1.05, 1.25, .06, 2.1, N)
 if h > 2.6:
  # True 3D architectural fascia signboard mounted flush on the storefront!
  box(x, y-d/2-.08, h-.32, min(w-.8, len(name)*.76+1.2), .14, .82, W)
  text3d(name, x, y-d/2-.18, h-.32, px=0.115, col=N)

def househistory():
 box(0, -20, -.10, 210, 110, .10, 0x8fb077)
 parcel(-13, 'house'); parcel(5, 'neighbor')
 for x in [-26, 26, 46]: tree(x, 10, 1.85)
 if t < 144.32:
  pavement(0, -12, 110, 3.4, 0, 0xa28d6e)
 else:
  pavement(0, -22, 160, 16.5, .02, 0x4b555c)
  pavement(0, -13.5, 160, 1.0, .035, 0x9aa2a6)
  pavement(0, -30.5, 160, 1.0, .035, 0x9aa2a6)
  box(0, -22, .42, 160, .65, .82, 0xbec2b8)
  for j in range(-18, 19):
   for y in [-26.2, -17.8]: pavement(j*4.2, y, 2.3, .14, .05, W)
  # 2 aligned poles supporting the crossbar cleanly over highway
  cyl(-2, -13.2, 3.4, .22, .22, 6.8, 0x7b858b)
  cyl(-2, -30.8, 3.4, .22, .22, 6.8, 0x7b858b)
  box(-2, -22, 6.4, .35, 18.2, .35, 0x7b858b)
  box(-2.22, -22, 6.5, .20, 10.6, 2.1, G)
  box(-2.34, -22, 7.42, .06, 10.2, .12, W)
  box(-2.34, -22, 5.58, .06, 10.2, .12, W)
  box(-2.34, -22, 6.65, .06, 6.4, .28, W)
  box(-2.34, -22, 6.10, .06, 4.2, .22, W)
  for i, y in enumerate([-28.2, -24.2, -19.8, -15.8]):
   spd = 11.0 + i * 1.4
   x = (-75 + (t - 144.32) * spd + i * 27) % 150 - 75
   car(x if i < 2 else -x, y, pi if i < 2 else 0, [B, 0xb76549, 0xd8dce0, 0x457a67][i])
  if t >= 150.16:
   pavement(30, -2.5, 38, 12.5, .022, 0x5d666b)
   pavement(30, 3.8, 38, 1.6, .035, 0xcac8b7)
   for sx in range(14, 47, 4):
    pavement(sx, -1.5, .12, 4.2, .04, W)
   for i, (x, nm, ak) in enumerate([(18,'MARKET',G),(30,'CAFE',R),(42,'PHARMACY',B)]):
    z = 3.2 * q(150.16 + i*.55, 151.3 + i*.55)
    if z > .05: shop(x, 8.2, 10.5, 7.2, z, nm, ak)
   for i, (cx, cy, ck) in enumerate([(16,-1.6,0xb96346),(24,-1.6,B),(32,-1.6,0x879d8a),(40,-1.6,0xd3c6af),(28,-5.8,G)]):
    car(cx, cy, pi/2 if cy > -4 else 0, ck)

def construction():
 shot(251.6, 273.2, (22,-28,15), (19,-23,11), (0,0,1.8), (0,0,1.8), 26, 24)
 box(0, 0, -.10, 80, 80, .10, 0x92b47b)
 pavement(0, -10.5, 48, 4.2, .01, 0x58646d)
 pavement(0, -7.6, 48, 1.3, .025, 0xcac8b7)
 for x in (-14, 14): tree(x, 4, 1.5)
 if t < 257.2:
  box(0, 0, .015, 13.5, 9.5, .03, 0xb59f79)
 else:
  box(0, 0, .04, 13.5, 9.5, .08, 0xac906c)
  if t < 262.0:
   mesh('excavator', lerp(-5.5, -2.8, q(257.3, 260.4)), 1.0, 0, .78, 0)
   ell(-5.4, 3.3, .28, 1.0*q(258.6, 261.2), .8, .32, 0x836447)
   person(5.2, -4.2, 4, -.7, reach=.2)
  base = q(261.6, 262.9)
  if base > 0 and t < 269.1:
   box(0, 0, .18*base, 10, 7.5, .36*base, 0xd2c8b6)
  if 262.8 <= t < 266.5:
   for i in range(11):
    x = -4.8 + i*.96; v = q(262.8+i*.08, 263.8+i*.08); h = 2.7*v
    if h > .03:
     for y in [-3.55, 3.55]: box(x, y, .36+h/2, .15, .15, h, 0xb88754)
   for i in range(7):
    y = -3.3 + i*1.1; v = q(263.2+i*.09, 264.0+i*.09); h = 2.7*v
    if h > .03:
     for x in [-4.8, 4.8]: box(x, y, .36+h/2, .15, .15, h, 0xb88754)
   if t >= 264.6:
    for y in [-3.55, 3.55]: box(0, y, 3.12, 9.9, .2, .2, WOOD)
    for x in [-4.8, 4.8]: box(x, 0, 3.12, .2, 7.3, .2, WOOD)
   if t >= 265.2:
    u_r = q(265.2, 266.2)
    roof(0, 0, 10.0, 7.4, 3.22, 1.9*u_r, 0xc89a64)
  if 266.5 <= t < 269.1:
   mesh('house', 0, 0, 0, 1, 0, lerp(.25, 6.25, q(266.5, 269.1)))
  if t >= 269.1:
   box(0, 0, .085, 15.5, 13.5, .08, 0x98b97c)
   box(4, -6.2, .15, 4, 5, .035, 0xcac6b8)
   box(-2, -5.9, .15, 1.1, 4, .035, 0xcac6b8)
   mesh('house', 0, 0, .14)
   tree(-6, -5.5, .9); shrubs(-4, -4.4)
   person(-2, lerp(-6.8, -4.9, q(269.4, 273.0)), 19, pi, walking=True, hold='box', step=t*8)
  elif t >= 262.5:
   worldlabel(0, -6.6, .9, 'LAND VALUE ONLY', R)

def school_scene():
 shot(104.68, 111.51, (19,-30,13), (13,-24,10), (0,-1,2.6), (0,-1,2.6), 33, 29)
 lawn(0, 0, 80, 60)
 pavement(0, -8.5, 62, 4.4, .015, 0xcac8b7)
 pavement(0, -13.4, 70, 5.8, .01, 0x58646d)
 # Main red-brick school building
 box(0, 1.0, 2.4, 23, 11, 4.8, 0xb0634b)
 roof(0, 1.0, 23.6, 11.6, 4.8, 2.6, 0x455866)
 # Recessed dark double doors + glass transoms
 box(0, -4.54, 1.55, 3.0, .12, 3.1, W)
 box(0, -4.60, 1.40, 2.6, .12, 2.8, N)
 for dx in (-0.65, 0.65): box(dx, -4.67, 1.85, .85, .06, .95, 0x7cb0c4)
 box(0, -4.65, 2.80, 2.5, .06, .35, 0x7cb0c4)
 # Open portico canopy + 4 free-standing white columns + front steps
 box(0, -5.45, 4.35, 8.2, 2.3, .90, 0xf2ece0)
 roof(0, -5.45, 8.6, 2.6, 4.80, 1.45, 0x455866)
 # TRUE 3D ARCHITECTURAL SIGNBOARD ON PORTICO FASCIA (Exact 3D perspective, NO floating 2D pill!)
 box(0, -6.62, 4.35, 7.6, .08, .78, N)
 text3d('PUBLIC SCHOOL', 0, -6.70, 4.35, px=0.115, col=W)
 for cx in (-3.4, -1.7, 1.7, 3.4): cyl(cx, -6.25, 2.0, .21, .21, 4.0, W)
 for s in range(3): box(0, -5.6 - s*.42, .12 + (2-s)*.12, 6.8 + s*.5, .55, .24, 0xcac8b7)
 # Rooftop white clock/bell tower
 box(0, -0.5, 7.6, 3.0, 3.0, 2.4, 0xf2ece0)
 roof(0, -0.5, 3.4, 3.4, 8.8, 1.5, 0x455866)
 box(0, -2.02, 7.7, 1.45, .08, 1.45, N)
 box(0, -2.07, 7.7, 1.25, .06, 1.25, W)
 box(0, -2.11, 7.90, .09, .05, .45, N)
 box(.18, -2.11, 7.70, .38, .05, .09, N)
 # Classroom windows
 for x in [-9, -6, 6, 9]:
  for z in [1.4, 3.2]:
   box(x, -4.55, z, 2.0, .06, 1.25, 0x6c9ab0)
   box(x, -4.58, z, 2.1, .03, .09, W)
 # Flagpole
 cyl(-12.2, -6.2, 4.2, .08, .08, 8.4, 0xd8dce0)
 box(-11.1, -6.2, 7.8, 2.1, .06, 1.2, B)
 for x in [-15.5, 15.5]: tree(x, 0, 1.55)
 school_bus(9.0, -13.2)
 # Dedicated 1994 school characters: Teacher (role=11) + 2 Students with backpacks (roles 12 & 13)
 u = q(105.0, 111.0)
 person(-5.5 + u*3.8, -8.3, 11, pi/2, True, step=t*7.2)
 person(-7.0 + u*3.8, -8.5, 12, pi/2, True, step=t*7.8+.6, scale=.65)
 person(-8.1 + u*3.8, -8.1, 13, pi/2, True, step=t*7.6+1.4, scale=.62)

def rect(x, y, w, h, k, alpha=1.0):
 c.set_source_rgba(*color(k), alpha); c.rectangle(x, y, w, h); c.fill()

def rrect(x, y, w, h, r, k, alpha=1.0, stroke=None, lw=2):
 if w <= 0.5 or h <= 0.5: return
 r = min(r, w/2, h/2)
 c.new_path()
 c.arc(x+w-r, y+r, r, -pi/2, 0)
 c.arc(x+w-r, y+h-r, r, 0, pi/2)
 c.arc(x+r, y+h-r, r, pi/2, pi)
 c.arc(x+r, y+r, r, pi, 3*pi/2)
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
 rrect(x - pw/2, y - h/2, pw, h, h/2, k)
 text(v, x, y, size, tc, pw - 16)

def cream_stage():
 rect(0, 0, 1280, 720, W, 1.0)
 c.set_source_rgba(*color(GRID), 0.70); c.set_line_width(1.3)
 hy = 425
 for i in range(1, 10):
  yy = hy + (i/9.0)**1.65 * 295
  c.move_to(0, yy); c.line_to(1280, yy); c.stroke()
 for i in range(-12, 13):
  c.move_to(640 + i*62, hy); c.line_to(640 + i*185, 720); c.stroke()
 c.set_source_rgba(*color(GRID), 0.28); c.set_line_width(1.0)
 for gx in range(80, 1280, 80):
  c.move_to(gx, 0); c.line_to(gx, hy); c.stroke()
 for gy in range(80, hy, 80):
  c.move_to(0, gy); c.line_to(1280, gy); c.stroke()

def padlock(x, y, s=1.0, locked=True, k=B):
 c.set_line_width(6*s); c.set_source_rgb(*color(k))
 c.new_path()
 if locked:
  c.arc(x, y - 16*s, 14*s, pi, 0)
  c.line_to(x + 14*s, y); c.move_to(x - 14*s, y - 16*s); c.line_to(x - 14*s, y)
 else:
  c.arc(x + 8*s, y - 24*s, 14*s, pi, -0.2)
  c.move_to(x - 6*s, y - 24*s); c.line_to(x - 6*s, y - 4*s)
 c.stroke()
 rrect(x - 22*s, y - 2*s, 44*s, 36*s, 6*s, k)
 rrect(x - 4*s, y + 10*s, 8*s, 14*s, 3*s, W)

def house_icon(x, y, s=1.0, k=N):
 c.set_source_rgb(*color(k))
 c.new_path()
 c.move_to(x - 52*s, y - 8*s); c.line_to(x, y - 52*s); c.line_to(x + 52*s, y - 8*s)
 c.close_path(); c.fill()
 rrect(x - 40*s, y - 10*s, 80*s, 56*s, 4*s, k)
 rrect(x - 12*s, y + 16*s, 24*s, 30*s, 3*s, W)
 rrect(x - 30*s, y + 2*s, 14*s, 14*s, 2*s, W)
 rrect(x + 16*s, y + 2*s, 14*s, 14*s, 2*s, W)

def pxy(p):
 a = (F*3)(); proj(*p, a)
 return a[0]*1280/WIDTH, a[1]*720/HEIGHT

def amount(x, y, z, label, value, accent=G): overlays.append(('amount', (x,y,z), label, value, accent))
def worldlabel(x, y, z, label, col=N): overlays.append(('label', (x,y,z), label, col))

use_3d = True

def scene():
 global use_3d
 use_3d = True

 if t < 8.16:
  shot(0, 8.16, (25,-43,16), (9,-39,11.5), (0,-.2,2.5), (0,-.2,2.5), 37, 32)
  street(); car(-24 + 5.2*t, -18.5, pi, 0x567e92)
 elif t < 9.87:
  shot(8.16, 9.87, (0,-15,34), (1,-13,36), (0,0,0), (0,0,0), 25, 24)
  lawn(0, 0, 42, 20); plan_3d(-6.2); plan_3d(6.2)
 elif t < 13.24:
  shot(9.87, 13.24, (-4,-33,5.5), (4,-31,5.5), (0,-1,2.6), (0,-1,2.6), 30, 28)
  street()
 elif t < 20.88:
  shot(13.24, 20.88, (0,-33,7.8), (0,-31,7.0), (0,-1,2.5), (0,-1,2.5), 34, 32)
  street(); person(-9.8, -6.6, 2, .08, hold='paper'); person(6.1, -6.6, 1, -.08, hold='redpaper')
  if t >= 14.5: amount(-8.5, -5.5, 7.6, 'PARCEL 101', '$3,600 / yr', G)
  if t >= 19.0: amount(8.5, -5.5, 7.6, 'PARCEL 102', '$5,400 / yr', R)
 elif t < 23.00:
  shot(20.88, 23.0, (0,-14,32), (0,-15,34), (0,0,0), (0,0,0), 25, 24)
  lawn(0, 0, 42, 20); plan_3d(-6.2); plan_3d(6.2)
 elif t < 26.84:
  shot(23.0, 26.84, (-5, 31, 18), (5, 30, 17), (0, 5, 1.5), (0, 5, 1.5), 35, 34)
  street(back=True)
 elif t < 32.00:
  shot(26.84, 32.0, (1,-22,6.5), (2,-19,5.2), (8,-6,1.5), (8,-6,1.6), 18, 16)
  street(); truck(14.8, -14.8, 0)
  box(3.8, -8.2, .77, .10, .10, 1.54, W); box(4.22, -8.2, 1.44, .90, .09, .10, W); box(4.28, -8.2, 1.08, .65, .07, .37, R)
  u = q(27.4, 31.6)
  person(6.8, lerp(-9.4, -5.1, u), 1, pi, walking=0.02<u<0.98, step=(t-27.4)*7.5, hold='box')
  person(5.2, -5.1, 0, .25, reach=.22*sin(pi*u))
 elif t < 36.72:
  # Real estate agent (role=3) showing prior bill to couple (roles 0, 1)
  shot(32.0, 36.72, (-3.8,-4.5,4.2), (-2.2,-4.0,3.8), (0,.4,.9), (0,.4,.9), 8.2, 7.6, True)
  office(0.0); person(-1.3, -.65, 1, pi, reach=.35*q(32.2, 34.5)); person(-2.5, -.60, 0, pi, reach=.15); person(.8, 1.65, 3, 0, hold='paper')
  if t >= 33.4: overlays.append(('corner_stat', 1050, 110, "PRIOR TAX BILL", "$3,600 / yr", G))
 elif t < 44.76:
  shot(36.72, 44.76, (1.5,-5.2,4.0), (1.0,-4.4,3.8), (-.3,.3,.8), (-.3,.3,.8), 7.8, 7.2, True)
  room(no_table=True); desk(-1.0, .1, 2.8); laptop(-1.0, .1); doc(-1.8, .1); doc(-.2, .1)
  person(-1.9, 1.1, 0, 0, reach=.28*sin(pi*q(37, 42))); person(-.2, 1.1, 1, 0, hold='paper')
  overlays.append(('budget_meter', False))
 elif t < 49.00:
  shot(44.76, 49.0, (-3.2,-5.0,3.4), (-2.6,-4.4,3.2), (-.3,1.1,1.0), (-.3,1.1,1.0), 6.8, 6.2, True)
  room(); person(-1.4, .5, 1, .15, hold='redpaper', mood=1); person(.2, .75, 0, -.3, reach=.35*q(45.5, 48.0))
  overlays.append(('budget_meter', True))
 elif t < 54.60:
  shot(49.0, 54.6, (34,-56,34), (26,-44,28), (0,-1,1.5), (0,-1,1.5), 76, 68)
  street(); car(-25 + 6.5*(t-49), -19, pi, B); car(18 - 5.5*(t-49), -15, 0, G)
 elif t < 59.00:
  # Bank loan officer (role=5, distinct from agent!) with borrower (role=1)
  shot(54.6, 59.0, (2.4,-4.4,4.4), (1.6,-3.9,4.1), (0,.4,.9), (0,.4,.9), 7.6, 7.0, True)
  office(0.0); person(-1.1, -.65, 1, pi, reach=.4*q(54.8, 57.0)); person(.6, 1.65, 5, 0, hold='paper')
 elif t < 63.36:
  use_3d = False; overlays.append(('d_30yr_lock',))
 elif t < 68.64:
  shot(63.36, 68.64, (15,-22,7.5), (13,-19,6.0), (8,-2.5,2.0), (8,-2.5,2.0), 18, 16)
  street(); person(5.2, -5.4, 1, pi/2); person(6.1, -5.4, 0, pi/2, reach=.22)
 elif t < 76.08:
  use_3d = False; overlays.append(('d_rent_vs_loan',))
 elif t < 79.48:
  shot(76.08, 79.48, (17,-22,7.2), (14,-18,5.4), (8,-4.5,1.8), (8,-4.5,1.8), 18, 15)
  street(); truck(15.2, -14.8, 0); person(7.2, -6.4, 1, pi, hold='box'); person(5.4, -5.0, 0, .25)
 elif t < 91.44:
  use_3d = False; overlays.append(('d_payment_split',))
 elif t < 93.16:
  shot(91.44, 93.16, (-2.6,-3.6,3.5), (-2.2,-3.2,3.3), (-.4,.2,.9), (-.4,.2,.9), 6.2, 5.8, True)
  room(no_table=True); desk(-1.0, 0); laptop(-1.0, 0); person(-1.0, 1.05, 1, 0, reach=q(91.6, 92.4))
  overlays.append(('autopay_badge',))
 elif t < 96.32:
  shot(93.16, 96.32, (4.8,-7.2,4.2), (3.8,-6.2,3.6), (0,.8,1.0), (0,.8,1.0), 9.4, 8.6, True)
  fu = q(93.35, 95.1); room(furnish_u=fu)
  person(lerp(-3.2, -1.5, fu), -.8, 1, .3, walking=fu<0.95, step=(t-93.16)*7.5, hold='box' if fu<0.85 else None)
  person(1.6, -.6, 0, -.3, reach=.2*sin(pi*fu))
  if fu < 0.9: box(2.6, -.8, .3, .6, .6, .6, 0xbd9361)
 elif t < 99.92:
  # County clerk (role=6, female with glasses, distinct from agent & banker!)
  shot(96.32, 99.92, (-4.2,-4.6,4.0), (-3.0,-4.0,3.6), (0,.6,.9), (0,.6,.9), 7.8, 7.2, True)
  office(0.0); person(.2, 1.65, 6, 0, reach=.38*sin(pi*q(96.32, 99.92)))
  if t >= 98.4: overlays.append(('corner_stat', 1055, 110, 'PARCEL 102', 'UPDATED', R))
 elif t < 104.68:
  use_3d = False; overlays.append(('d_rewind_1994',))
 elif t < 111.51:
  school_scene()
 elif t < 115.84:
  # 1994 Polling Station with completely unique 1994 Michigan voters (roles 14, 15, 16)
  shot(111.51, 115.84, (-3.6,-5.2,3.6), (-2.6,-4.4,3.3), (0,.6,1.0), (0,.6,1.0), 7.4, 6.8, True)
  room(office=True)
  box(1.1, .8, .55, 1.1, .9, 1.1, 0x3b4d5c); box(1.1, .8, 1.12, 1.16, .96, .08, W); box(1.1, .8, 1.17, .52, .08, .03, N)
  u = q(111.8, 114.2)
  person(-.2, .8, 14, -pi/2, reach=.45*sin(pi*u), hold='paper' if u < 0.75 else None)
  person(-2.1, 1.5, 15, -.35)
  person(2.6, 1.4, 16, .3, hold='paper')
  if t >= 114.4: overlays.append(('corner_stat', 1040, 115, '1994 BALLOT', 'PROPOSAL A ✓', G))
 elif t < 124.00:
  shot(115.84, 124.0, (-18,-23,8), (-16,-18,6.2), (-8,-2,2), (-8,-2,2), 18, 15.5)
  street(); person(-10, -6.4, 2, 0, hold='paper')
 elif t < 133.12:
  use_3d = False; overlays.append(('d_cap_rule',))
 elif t < 138.96:
  shot(133.12, 138.96, (30,-44,24), (24,-40,19), (0,-1,2), (0,-1,2), 65, 56)
  street(); car(-23 + 6.5*(t-133.12), -19, pi, 0x537f91); car(18 - 5.6*(t-133.12), -15, 0, 0xb57558)
 elif t < 144.32:
  # Illustrative 20-years-ago homeowner (role=17, distinct from Parcel 101 neighbor!)
  shot(138.96, 144.32, (-10,-19,8), (-17,-18,7), (-13,-1,2), (-13,-1,2), 22, 20)
  househistory(); person(-15, -5.8, 17, 0, hold='paper')
 elif t < 150.16:
  shot(144.32, 150.16, (34,-48,28), (22,-42,21), (-4,-18,1), (-4,-18,1), 74, 64)
  househistory()
 elif t < 154.24:
  shot(150.16, 154.24, (44,-24,18), (34,-20,13), (30,3,2), (30,3,2), 46, 40)
  househistory()
 elif t < 159.44:
  # Unique background buyers/shoppers (roles 14, 15, 18, 19, 8) — ZERO main character clones!
  shot(154.24, 159.44, (22,-24,11), (18,-20,9), (12,-2,1.8), (12,-2,1.8), 38, 33)
  househistory(); u = q(154.24, 159.44)
  for i, (px, py, rl) in enumerate([(12, 2.2, 14), (15.5, 1.5, 18), (19.5, 2.5, 19), (23, 1.8, 15), (26.5, 2.1, 8)]):
   person(px + u*1.8, py, rl, pi/2, True, step=t*6.5 + i*1.3)
 elif t < 166.00:
  use_3d = False; overlays.append(('d_value_vs_income',))
 elif t < 173.04:
  # Same illustrative retired homeowner (role=17)
  shot(166.0, 173.04, (-20,-22,7.0), (-18,-19,5.5), (-13,-2.5,2.0), (-13,-2.5,2.0), 19, 16.5)
  househistory(); person(-13, -6.0, 17, 0, hold='paper')
 elif t < 187.76:
  use_3d = False; overlays.append(('d_gap_chart',))
 elif t < 198.56:
  use_3d = False; overlays.append(('d_two_numbers',))
 elif t < 217.12:
  shot(198.56, 217.12, (0,-36,15), (0,-33,13.5), (0,-5.5,-1.5), (0,-5.5,-1.5), 36, 34)
  street(); overlays.append(('assess_strip', False))
 elif t < 218.86:
  shot(217.12, 218.86, (16,-20,7.2), (14,-18,6.2), (8,-.2,2.0), (8,-.2,2.0), 17, 15)
  street(); box(4.4, -8.0, .77, .10, .10, 1.54, W); box(4.82, -8.0, 1.44, .90, .09, .10, W); box(4.88, -8.0, 1.08, .65, .07, .37, R)
  worldlabel(4.88, -8.08, 1.65, 'SOLD', R)
 elif t < 226.56:
  # County clerk (role=6) processing Parcel 102 transfer with buyer (role=1)
  shot(218.86, 226.56, (-4.2,-5.0,4.2), (-2.8,-4.2,3.8), (-.4,.5,1.0), (-.4,.5,1.0), 8.2, 7.6, True)
  office(-.8); person(-1.6, -.65, 1, pi, reach=.25); person(-.2, 1.65, 6, 0, hold='paper')
  overlays.append(('uncap_badge',))
 elif t < 237.20:
  shot(226.56, 237.20, (0,-36,14.5), (0,-33,13.0), (0,-5.5,-1.5), (0,-5.5,-1.5), 36, 34)
  street(); overlays.append(('assess_strip', True))
 elif t < 246.08:
  use_3d = False; overlays.append(('d_tax_math',))
 elif t < 251.60:
  shot(246.08, 251.60, (-2,-31,7.5), (2,-29,6.8), (0,-1,2.4), (0,-1,2.4), 32, 30)
  street(); person(-9.6, -6.6, 2, .05, hold='paper'); person(6.2, -6.6, 1, -.05, hold='redpaper')
  amount(-8.5, -5.5, 7.5, 'PRIOR OWNER', '$3,600 / yr', G)
  amount(8.5, -5.5, 7.5, 'NEW OWNER', '$5,400 / yr', R)
 elif t < 273.19:
  construction()
 elif t < 280.88:
  # New-build buyer couple (roles 18 & 19 — distinct from Michigan Parcel 102 couple!)
  shot(273.19, 280.88, (-3.6,-5.2,3.8), (-2.6,-4.6,3.5), (-.5,.6,1.0), (-.5,.6,1.0), 8.0, 7.4, True)
  room(); person(-1.9, .4, 19, .15, hold='redpaper', mood=1); person(-.6, .6, 18, -.25, reach=.25)
  overlays.append(('lot26_mini',))
 elif t < 287.44:
  # Two distinct county/state tax officials (roles 7 & 8)
  shot(280.88, 287.44, (3.6,-5.0,4.0), (2.2,-4.6,3.5), (0,.5,1.0), (0,.5,1.0), 8.2, 7.6, True)
  office(0.0); person(-1.0, 1.65, 7, 0, hold='paper'); person(1.3, 1.45, 8, 0, reach=.22*sin(pi*q(281, 286)))
 elif t < 292.40:
  shot(287.44, 292.40, (-18,-22,8), (-16,-19,6.2), (-8,-2,2), (-8,-2,2), 20, 16.5)
  street(); person(-10, -6.4, 2, 0, hold='paper')
 elif t < 298.24:
  use_3d = False; overlays.append(('d_monthly_150',))
 elif t < 307.36:
  shot(298.24, 307.36, (-2.8,-5.8,3.6), (-1.8,-5.2,3.4), (0,1.0,1.0), (0,1.0,1.0), 8.2, 7.6, True)
  room(); person(-1.7, .5, 1, .2, hold='paper'); person(.2, .6, 0, -.3, reach=.2*sin(pi*q(300, 306)))
 elif t < 310.32:
  shot(307.36, 310.32, (15,-19,5.2), (12,-17,4.4), (6,-7.2,1.1), (6,-7.2,1.1), 12.5, 10.5)
  street(); u = q(307.36, 310.32)
  person(lerp(5.8, 6.0, u), lerp(-9.1, -6.4, u), 0, pi, walking=True, hold='redpaper', step=(t-307.36)*6.5)
 elif t < 319.12:
  use_3d = False; overlays.append(('d_insurance_jump',))
 elif t < 320.78:
  shot(319.12, 320.78, (17,-17,16), (14,-16,14), (8,0,4), (8,0,4), 15, 13); street()
 elif t < 323.39:
  # Dedicated electrical inspector (role=9, grey uniform + blue cap, distinct from construction worker!)
  shot(320.78, 323.39, (4,-5,3.7), (3,-4,3.4), (0,1,1.5), (0,1,1.5), 6.2, 5.7, True)
  room(empty=True, utility=True)
  box(0, 3.75, 1.62, .7, .21, 1.1, 0x6e7e83); box(0, 3.62, 1.62, .6, .04, 1.0, N)
  for j in range(6):
   for i in [-1, 1]: box(i*.13, 3.58, 1.97-.13*j, .20, .045, .105, 0x849aa2)
  box(0, 3.76, 2.65, .09, .11, 1.0, 0x657276)
  person(-.6, 2.65, 9, pi, reach=.45, hold='tool'); cyl(-3.3, 2.8, .95, .49, .49, 1.90, 0xd9d9c8)
 elif t < 326.63:
  shot(323.39, 326.63, (16,-19,8), (14,-18,7), (8,-.7,3), (8,-.7,3), 19, 17); street()
 elif t < 329.80:
  # Dedicated insurance underwriter (role=10, burgundy suit, dark skin)
  shot(326.63, 329.80, (-3.8,-4.8,3.9), (-2.6,-4.0,3.5), (0,.6,1.0), (0,.6,1.0), 7.6, 7.0, True)
  office(0.0); person(-.2, 1.65, 10, 0, hold='paper')
 else:
  shot(329.8, 334.0, (19,-22,16), (17,-20,14), (0,0,2), (0,0,2), 23, 22)
  lawn(0, 0, 32, 28); pavement(0, 0, 21, 12, .02, 0xd1cfbf)
  mesh('house', -4, 0); worldlabel(-4, -5, 7.4, 'REPLACEMENT COST')
  if t >= 330.5:
   for i in range(6):
    for j in range(3): box(4.5+i*.20, -2.5, .10+j*.14, .13, 3.5, .12, WOOD)
   worldlabel(5, -4.5, .75, 'Framing')
  if t >= 331.4:
   for i in range(5):
    for j in range(3): box(4.3+i*.28, 1.5, .14+j*.15, .25, 1.35, .13, 0xaeb2b2)
   worldlabel(5, .8, .80, 'Roofing')
  if t >= 332.3:
   for i in range(3):
    box(8.3, 1.4+i*.6, .75, .13, .52, 1.5, 0x8bb5c4)
    box(8.22, 1.4+i*.6, .75, .045, .61, .07, W)
   worldlabel(8.3, .8, 1.35, 'Windows')

def overlay(o):
 k = o[0]
 if k == 'amount':
  _, p, a, b, co = o; x, y = pxy(p)
  x = max(165, min(1115, x)); y = max(72, min(555, y)); w, h = 280, 96
  rrect(x - w/2 + 4, y - h/2 + 6, w, h, 12, N, 0.16); rrect(x - w/2, y - h/2, w, h, 12, W, 0.98, co, 2.0)
  rrect(x - w/2, y - h/2, w, 30, 10, co); rect(x - w/2, y - h/2 + 20, w, 10, co)
  text(a, x, y - h/2 + 15, 16, W, w - 16); text(b, x, y + 14, 38, co, w - 18)
 elif k == 'label':
  _, p, a, co = o; x, y = pxy(p)
  if x < -80 or x > 1360 or y < 12 or y > 610: return
  c.set_font_size(18); w = min(440, c.text_extents(a).width + 28)
  rrect(x - w/2, y - 16, w, 32, 16, W, 0.96, co, 1.6); text(a, x, y, 18, co, w - 14)
 elif k == 'corner_stat':
  _, x, y, lbl, val, co = o; w, h = 320, 102
  rrect(x - w/2 + 4, y - h/2 + 6, w, h, 12, N, 0.16); rrect(x - w/2, y - h/2, w, h, 12, W, 0.97, co, 2.2)
  rrect(x - w/2, y - h/2, w, 32, 10, co); rect(x - w/2, y - h/2 + 20, w, 12, co)
  text(lbl, x, y - h/2 + 16, 16, W, w - 16); text(val, x, y + 15, 36, co, w - 20)
 elif k == 'budget_meter':
  breaking = o[1]; x, y, w, h = 840, 56, 390, 148
  rrect(x + 4, y + 6, w, h, 12, N, 0.14); rrect(x, y, w, h, 12, W, 0.96, R if breaking else G, 2.0)
  text('1 YEAR LATER' if breaking else 'MONTHLY BUDGET', x + w/2, y + 24, 17, R if breaking else INK)
  shift = q(45.5, 48.2) if breaking else 0.0; bx, by, bw, bh = x + 22, y + 48, w - 44, 42
  rrect(bx, by, bw, bh, 7, W2); rrect(bx, by, bw*0.52, bh, 7, B)
  w_ti = bw * (0.20 + 0.20*shift); rrect(bx + bw*0.52 + 3, by, w_ti, bh, 7, R if breaking else G)
  w_left = max(14, bw * (0.28 - 0.20*shift) - 6); rrect(bx + bw*0.52 + w_ti + 6, by, w_left, bh, 7, Y if breaking else 0x4ca180)
  text('Loan', bx + bw*0.26, by + bh + 22, 15, B); text('Tax+Ins', bx + bw*0.52 + w_ti/2, by + bh + 22, 15, R if breaking else G)
  if not breaking: text('Left', bx + bw - 26, by + bh + 22, 15, G)
 elif k == 'autopay_badge':
  on = t >= 92.45; u = q(92.05, 92.55); x, y, w, h = 880, 62, 340, 118
  rrect(x + 4, y + 6, w, h, 14, N, 0.16); rrect(x, y, w, h, 14, W, 0.98, G if on else GRID, 2.4)
  text('AUTOPAY  •  $2,000', x + w/2, y + 28, 18, INK)
  tx, ty = x + 115, y + 54; rrect(tx, ty, 110, 46, 23, G if on else 0xb7c0c4); rrect(tx + 5 + 58*u, ty + 5, 36, 36, 18, W)
  text('ON' if on else 'OFF', x + 265, y + 77, 22, G if on else INK)
 elif k == 'uncap_badge':
  unlocked = t >= 222.5; x, y, w, h = 875, 58, 355, 165
  rrect(x + 4, y + 6, w, h, 14, N, 0.16); rrect(x, y, w, h, 14, W, 0.98, R if unlocked else B, 2.4)
  padlock(x + w/2, y + 62, 0.95, not unlocked, R if unlocked else B)
  text('CAP REMOVED' if unlocked else 'CAP ACTIVE', x + w/2, y + 122, 22, R if unlocked else B)
  if t >= 224.8: text('Next calendar year', x + w/2, y + 148, 16, INK)
 elif k == 'lot26_mini':
  x, y, w, h = 835, 56, 395, 220
  rrect(x + 4, y + 6, w, h, 14, N, 0.16); rrect(x, y, w, h, 14, W, 0.97, R, 2.0)
  text('LOT 26 ASSESSMENT', x + w/2, y + 26, 18, N)
  u1 = q(273.5, 275.5); u2 = q(277.2, 279.2); yb = y + 178
  rrect(x + 65, yb - 48*u1, 95, 48*u1, 6, B); text('Land only', x + 112, yb + 20, 16, B)
  if t >= 277.2: rrect(x + 235, yb - 122*u2, 95, 122*u2, 6, R); text('Land + House', x + 282, yb + 20, 16, R)
 elif k == 'assess_strip':
  post = o[1]
  for i, cx in enumerate([330, 950]):
   val = ''
   if (i == 0 and t >= 212.39) or (i == 1 and t >= 214.17):
    if post and i and t >= 227.5: val = f'${int(lerp(100, 150, q(227.5, 234.0)))*1000:,}'
    else: val = '$100,000'
   co = R if (post and i) else (G if i == 0 else B); w, h = 550, 118; x0, y0 = cx - w/2, 502
   rrect(x0 + 4, y0 + 5, w, h, 12, N, 0.18); rrect(x0, y0, w, h, 12, W, 0.98, co, 2.2)
   rrect(x0, y0, w, 32, 10, co); rect(x0, y0 + 20, w, 12, co)
   text(f'PARCEL {101+i}' + ('  •  UNCAPPED' if (post and i and t >= 228.0) else ''), cx, y0 + 16, 17, W)
   for j, (clbl, cval, cc) in enumerate([('Market', '$300k' if t >= 200.77 else '—', N), ('SEV (50%)', '$150k' if t >= 205.74 else '—', B), ('Taxable', val if val else '—', co)]):
    xx = x0 + (j + 0.5) * (w / 3.0)
    if j > 0: line(x0 + j*(w/3.0), y0 + 42, x0 + j*(w/3.0), y0 + h - 12, GRID, 1.2)
    text(clbl, xx, y0 + 54, 15, INK); text(cval, xx, y0 + 88, 28, cc)
 elif k == 'd_30yr_lock':
  cream_stage(); u = q(59.1, 62.6); padlock(640, 190, 1.5, True, B); text('FIXED INTEREST RATE', 640, 275, 28, B)
  line(190, 395, 1090, 395, GRID, 8.0)
  if u > 0.01: line(190, 395, 190 + 900*u, 395, G, 8.0)
  for idx, (lx, lt) in enumerate([(190,'YEAR 1'), (490,'YEAR 10'), (790,'YEAR 20'), (1090,'YEAR 30')]):
   rrect(lx - 10, 385, 20, 20, 10, G if u >= idx/3.0 else GRID); text(lt, lx, 438, 20, G if u >= idx/3.0 else INK)
 elif k == 'd_rent_vs_loan':
  cream_stage(); rrect(150, 110, 980, 485, 16, 0xffffff, 0.97, GRID, 2.0)
  rrect(210, 142, 20, 20, 4, R); text('Rent', 240, 152, 22, R, 120, 'left')
  rrect(360, 142, 20, 20, 4, B); text('Fixed Loan P&I', 390, 152, 22, B, 220, 'left')
  x0, y_top, y_bot = 215, 195, 520
  for i in range(5): line(x0, y_top+(y_bot-y_top)*i/4, 1070, y_top+(y_bot-y_top)*i/4, GRID, 1.2)
  for i in range(5):
   cx = x0 + 75 + i * 170; hr = (120 + i * 40) * q(68.7 + i*.45, 69.3 + i*.45); hl = 120 * q(71.8 + i*.35, 72.5 + i*.35)
   rrect(cx - 48, y_bot - hr, 44, hr, 5, R); rrect(cx + 4, y_bot - hl, 44, hl, 5, B); text(f'Year {i+1}', cx, y_bot + 30, 20, INK)
 elif k == 'd_payment_split':
  cream_stage()
  if t >= 81.0: text('$2,000 / mo', 640, 140, 64, N)
  sep = q(86.44, 87.9)
  bx, by, bw, bh = 135, 245, 730, 88
  rrect(bx, by, bw, bh, 12, W2, 1.0, GRID, 2.0)
  if t >= 82.39:
   u1 = q(82.39, 83.4); rrect(bx, by, bw * u1, bh, 12, B)
   if u1 > 0.35: text('$1,600', bx + bw/2, by + bh/2, 42, W)
  if t >= 83.4: text('Principal & Interest (Fixed)', bx + bw/2, by + bh + 44, 24, B)
  if t >= 86.44:
   sx = bx + bw + 20 + 30*sep; sw = 250
   rrect(sx - 18, by - 46, sw + 36, bh + 122, 16, 0xffffff, 0.96*sep, G, 2.5)
   text('SEPARATE ACCOUNT', sx + sw/2, by - 22, 16, G)
   rrect(sx, by, sw * q(86.44, 87.2), bh, 12, G)
   if sep > 0.35: text('$400', sx + sw/2, by + bh/2, 36, W)
   lbl = 'Tax + Insurance' if t >= 89.8 else ('Property Tax' if t >= 88.6 else 'Escrow')
   text(lbl, sx + sw/2, by + bh + 40, 21, G, sw + 20)
 elif k == 'd_rewind_1994':
  cream_stage(); u = q(100.2, 103.5); yr = int(lerp(2026, 1994, u))
  text('MICHIGAN', 640, 185, 28, INK); text(str(yr), 640, 305, 124, B if yr == 1994 else N)
  line(200, 445, 1080, 445, GRID, 8.0); px = lerp(1050, 230, u)
  line(px, 445, 1050, 445, B, 8.0); rrect(px - 14, 431, 28, 28, 14, B)
  text('1994', 230, 488, 22, B); text('TODAY', 1050, 488, 22, INK)
 elif k == 'd_cap_rule':
  cream_stage(); rrect(160, 140, 960, 415, 16, 0xffffff, 0.97, GRID, 2.0); text('ANNUAL TAXABLE VALUE CAP', 640, 188, 24, N)
  u1 = q(129.0, 130.5); text('Inflation', 220, 285, 26, N, 200, 'left'); rrect(440, 260, 480, 50, 8, W2); rrect(440, 260, 288 * u1, 50, 8, G)
  if t >= 129.4: text('3%', 955, 285, 36, G, 100, 'left')
  u2 = q(131.0, 131.9); text('Ceiling', 220, 385, 26, N, 200, 'left'); rrect(440, 360, 480, 50, 8, W2); rrect(440, 360, 480 * u2, 50, 8, B)
  if t >= 131.1: text('5%', 955, 385, 36, B, 100, 'left')
  if t >= 131.8: pill('LOWER VALUE APPLIES  →  3%', 640, 490, G, W, 24, 32, 48)
 elif k == 'd_value_vs_income':
  cream_stage(); rrect(110, 125, 500, 450, 16, 0xffffff, 0.97, G, 2.5); text('HOME VALUE', 360, 175, 26, G)
  u1 = q(159.5, 162.4)
  for j in range(5): h = (60 + j * 48) * cl(u1 * 1.4 - j * 0.12); rrect(165 + j*82, 515 - h, 54, h, 6, G)
  rrect(670, 125, 500, 450, 16, 0xffffff, 0.97, B, 2.5); text("OWNER'S INCOME", 920, 175, 26, B)
  if t >= 162.5:
   u2 = q(162.5, 165.4)
   for j in range(5): h = (82 + j * 2) * cl(u2 * 1.4 - j * 0.12); rrect(725 + j*82, 515 - h, 54, h, 6, B)
 elif k == 'd_gap_chart':
  cream_stage(); rrect(140, 110, 1000, 485, 16, 0xffffff, 0.97, GRID, 2.0)
  rrect(210, 142, 20, 20, 4, B); text('State Equalized Value', 240, 152, 20, B, 260, 'left')
  rrect(560, 142, 20, 20, 4, G); text('Taxable Value (Capped)', 590, 152, 20, G, 280, 'left')
  x0, y_top, y_bot = 210, 200, 535
  for i in range(5): line(x0, y_top+(y_bot-y_top)*i/4, 1075, y_top+(y_bot-y_top)*i/4, GRID, 1.2)
  for i in range(10):
   v = q(173.2 + i*.7, 175.2 + i*.7); ha = (55 + i*i*2.6) * v; hb = (55 + i*6.5) * v; cx = x0 + 25 + i * 84
   rrect(cx, y_bot - ha, 30, ha, 4, B)
   if t >= 176.5: rrect(cx + 34, y_bot - hb, 30, hb, 4, G)
  if t >= 182.5: pill('GROWING GAP', 360, 250, R, W, 22, 28, 44)
 elif k == 'd_two_numbers':
  cream_stage(); house_icon(640, 185, 1.35, N); line(640, 250, 370, 315, B, 3.5)
  if t >= 194.2: line(640, 250, 910, 315, G, 3.5)
  rrect(155, 320, 430, 215, 16, 0xffffff, 0.98, B, 3.0); text('State Equalized Value', 370, 380, 28, B, 390)
  if t >= 191.0: text('50% of Cash Value', 370, 455, 32, N, 390)
  if t >= 194.2:
   rrect(695, 320, 430, 215, 16, 0xffffff, 0.98, G, 3.0); text('Taxable Value', 910, 380, 30, G, 390); text('Tax Bill Base', 910, 455, 32, N, 390)
 elif k == 'd_tax_math':
  cream_stage(); rrect(140, 175, 1000, 310, 16, 0xffffff, 0.98, GRID, 2.0)
  rrect(185, 235, 260, 170, 12, W2, 1.0, B, 2.0); text('EXTRA TAXABLE', 315, 280, 18, INK); text('+$50,000', 315, 345, 42, B); text('×', 485, 320, 48, N)
  if t >= 239.0: rrect(525, 235, 255, 170, 12, W2, 1.0, N, 2.0); text('TAX RATE', 652, 280, 18, INK); text('$36 / $1,000' if t >= 240.4 else '$36', 652, 345, 34, N)
  if t >= 243.8: text('=', 815, 320, 48, N); rrect(850, 235, 245, 170, 12, R); text('EXTRA TAX', 972, 280, 18, W); text('+$1,800/yr', 972, 345, 38, W)
 elif k == 'd_monthly_150':
  cream_stage(); text('$1,800 / year', 640, 130, 56, R)
  for i, m in enumerate(['JAN','FEB','MAR','APR','MAY','JUN','JUL','AUG','SEP','OCT','NOV','DEC']):
   mx = 220 + (i % 6) * 168; my = 240 + (i // 6) * 112; u = q(293.0 + i*.18, 293.5 + i*.18)
   rrect(mx - 66, my - 38, 132, 76, 10, W2, 1.0, GRID, 1.5); rrect(mx - 66, my - 38, 132*u, 76, 10, G)
   text(m, mx, my - 12, 18, W if u > 0.5 else INK)
   if u > 0.6: text('+$150', mx, my + 16, 22, W)
  if t >= 295.8: pill('+$150 / MONTH', 640, 500, R, W, 30, 38, 56)
 elif k == 'd_insurance_jump':
  cream_stage(); rrect(160, 140, 960, 415, 16, 0xffffff, 0.97, GRID, 2.0); text('HOMEOWNERS INSURANCE', 640, 188, 24, N)
  u1 = q(311.6, 313.2); text('Last year', 215, 275, 26, N, 200, 'left'); rrect(425, 250, 520, 50, 8, W2); rrect(425, 250, 260*u1, 50, 8, G)
  if t >= 312.3: text('$1,200', 975, 275, 36, G, 130, 'left')
  if t >= 314.4:
   u2 = q(314.4, 316.0); text('Renewal', 215, 375, 26, N, 200, 'left'); rrect(425, 350, 520, 50, 8, W2); rrect(425, 350, 520*u2, 50, 8, R)
   if t >= 315.1: text('$2,400', 975, 375, 36, R, 130, 'left')
  if t >= 316.8: pill('0 CLAIMS FILED', 640, 485, N, W, 24, 34, 48)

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
 if i >= 0 and t < 334:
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
   Image.fromarray(np.stack(((a>>16)&255, (a>>8)&255, a&255), 2).astype('uint8')).save('/tmp/v6_' + arg + '.jpg', quality=93)
 else:
  w, f, a, b = map(int, sys.argv[1:])
  for n in range(a, b): sys.stdout.buffer.write(draw(n / f, w).tobytes())
