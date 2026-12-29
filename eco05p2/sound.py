import numpy as np, wave, math
sr = 48000; rng = np.random.default_rng(502)
DUR = 463
out = np.zeros((DUR * sr, 2), np.float32)

def fx(a, d, f, h, level, x=0, mode=''):
 n = int(sr * d); s = int(sr * a)
 if s + n > len(out): n = len(out) - s
 if n <= 2: return
 u = np.arange(n) / n
 def noise(hz):
  m = max(3, int(hz * d))
  return np.interp(u, np.arange(m) / m, rng.normal(size=m))
 env = np.sin(np.pi * u) ** 2
 v = noise(f) - noise(h) * .4
 if mode == 'tap':
  v = (.4 * noise(f) + np.sin(6.283 * f * u * d) + .24 * np.sin(6.283 * h * u * d)) * np.exp(-u * 9)
  env = np.minimum(1, u * 120)
 elif mode == 'paper':
  v *= noise(32)
 elif mode == 'car':
  v += .54 * np.sin(6.28 * d * (94 * u - 9 * u * u)); x = 1.6 * u - .8
 elif mode == 'storm':
  v = noise(180) * 0.7 + noise(900) * 0.25
 for i in range(2):
  out[s:s+n, i] += v * env * level * (1 + (2*i - 1) * x) * .65

# Outdoor ambient beds
for a, b in [(0,59),(72,100),(133,152),(173,178),(358,397),(425,436)]:
 fx(a, b-a, 410, 102, .010); fx(a, b-a, 1200, 120, .0025)
# Fire crackle (13.5 - 18s)
for j in range(18): fx(13.6 + j*.22, .12, 1600 + rng.integers(800), 400, .045, (j%3-1)*.3, 'tap')
# Construction hammers & excavator (28 - 58s)
fx(41.5, 3.2, 150, 74, .05)
for j in range(12): fx(28.5 + j*.65, .18, 190, 640, .10, .2, 'tap')
for j in range(10): fx(50.0 + j*.70, .18, 185, 620, .10, -.2, 'tap')
# Hailstorm rumble + hail impacts (76 - 83.5s)
fx(76.5, 7.2, 220, 80, .075, 0, 'storm')
for j in range(26): fx(78.5 + j*.18, .07, 900 + rng.integers(600), 2200, .065, rng.uniform(-.5,.5), 'tap')
# Vans & traffic
for a in [5.5, 29.0, 48.2, 89.8, 387.0]: fx(a, 4.2, 540, 1780, .045, 0, 'car')
# Paper/document/statement rustles & stamp
for a in [101, 105, 113, 153, 162, 204, 230, 233.4, 240, 297, 334, 410, 426, 437.5, 442.2]:
 fx(a, .52, 5200, 1000, .048, .1, 'paper')
fx(158.0, .22, 160, 420, .16, 0, 'tap') # NON-RENEWAL stamp
# Water heater drips (350 - 358s)
for j in range(12): fx(350.5 + j*.62, .09, 1150, 2400, .07, -.3, 'tap')
# Roofer hammers (360 - 373s)
for j in range(14): fx(360.5 + j*.82, .16, 210, 680, .09, .2, 'tap')
# Footsteps & final underline tap
for j in range(16): fx(426.2 + j*.48, .16, 115 + 10*(j%2), 290, .075, (-1)**j*.2, 'tap')
fx(460.4, .22, 340, 620, .13, 0, 'tap')
# Subtle continuous room tone
for a in range(0, DUR, 2):
 n = min(2 * sr, DUR * sr - a * sr); u = np.arange(n) / sr
 for j in range(2):
  out[a*sr:a*sr+n, j] += .00045 * rng.normal(size=n) + .0016 * np.interp(u, np.arange(2001)/1000, rng.normal(size=2001)) * np.sin(np.pi*u/2)**2

with wave.open('fx.wav', 'wb') as w:
 w.setparams((2, 2, sr, 0, 'NONE', ''))
 w.writeframes((np.clip(out * 2, -.87, .87) * 32767).astype('<i2').tobytes())
