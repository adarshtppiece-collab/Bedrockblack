import numpy as np, wave
sr = 48000; rng = np.random.default_rng(602)
DUR = 426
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
 elif mode == 'car':
  v += .54 * np.sin(6.28 * d * (94 * u - 9 * u * u)); x = 1.6 * u - .8
 for i in range(2):
  out[s:s+n, i] += v * env * level * (1 + (2*i - 1) * x) * .65

# Phone taps & notification cues
for at in [14.60, 18.10, 31.85, 35.10, 38.77, 45.80, 195.40, 203.14, 205.80, 412.10]:
 fx(at, .075, 1400, 3200, .028, .08, 'tap')
# Auto shop ambient bed
for a, b in [(1.44, 11.56), (302.28, 311.51), (317.88, 320.80)]:
 fx(a, b - a, 240, 90, .009)
# Monday morning car drive
fx(327.16, 7.32, 95, 380, .016, 0, 'car')
# Subtle continuous room tone
for a in range(0, DUR, 2):
 n = min(2 * sr, DUR * sr - a * sr); u = np.arange(n) / sr
 for j in range(2):
  out[a*sr:a*sr+n, j] += .00045 * rng.normal(size=n) + .0016 * np.interp(u, np.arange(2001)/1000, rng.normal(size=2001)) * np.sin(np.pi*u/2)**2

with wave.open('fx.wav', 'wb') as w:
 w.setparams((2, 2, sr, 0, 'NONE', ''))
 w.writeframes((np.clip(out * 2, -.87, .87) * 32767).astype('<i2').tobytes())
