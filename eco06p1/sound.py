import numpy as np, wave, math
sr = 48000; rng = np.random.default_rng(502)
DUR = 450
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

# Foley tied to visible action rather than unrelated narration.
for at in [10.24,11.36,12.49,14.30,19.07,20.12,22.59,26.52,31.98,34.90,41.0,96.28,97.88,99.72,276.35,280.36,291.16,293.20,368.84,371.96,440.36]:
 fx(at,.075,1400,3200,.028,.08,'tap')
for at in [74.99,76.1,77.2]:
 fx(at,.09,900,2600,.035,-.14,'tap')
for a,b in [(78.28,81.99),(141.8,145.88),(356.44,359.13),(380.44,387.68),(406.8,410.52)]:
 fx(a,b-a,250,80,.007)
 for j in range(int((b-a)/.66)):fx(a+j*.66,.12,140,500,.020,(-1)**j*.15,'tap')
for a,b in [(281.32,288.36),(299.48,302.84)]:
 fx(a,b-a,95,380,.014,0,'car')
for at in [71.3,92.9,198.95,201.85,206.65,336.7,410.9]:
 fx(at,.32,1800,600,.017,.15,'paper')
# Subtle continuous room tone
for a in range(0, DUR, 2):
 n = min(2 * sr, DUR * sr - a * sr); u = np.arange(n) / sr
 for j in range(2):
  out[a*sr:a*sr+n, j] += .00045 * rng.normal(size=n) + .0016 * np.interp(u, np.arange(2001)/1000, rng.normal(size=2001)) * np.sin(np.pi*u/2)**2

with wave.open('fx.wav', 'wb') as w:
 w.setparams((2, 2, sr, 0, 'NONE', ''))
 w.writeframes((np.clip(out * 2, -.87, .87) * 32767).astype('<i2').tobytes())
