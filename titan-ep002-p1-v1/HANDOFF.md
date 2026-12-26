# WHITE HOLE — EP002 Part 1 (V4) -> Part 2 Continuity Handoff (`HANDOFF.md`)

## Exact Final Frame State (`t = 368.500 s`, Frame `11,055` @ 30 FPS)
Part 2 MUST open directly from this exact camera, world, liquid, and lighting state over **Ligeia Mare**:

- **Timeline Boundary:** `AUDIO_END = 366.000 s`, `HOLD = 2.500 s`, `TOTAL_SEC = 368.500 s`, `TOTAL_FRAMES = 11055` @ 30 FPS.
- **World Coordinate System:** `1.0 unit = 100 meters`, `+Y` up, `+Z` forward (northward out of Vid Flumina mouth into Ligeia Mare).
- **Liquid Methane Sea Surface:** `y = 0.08` (pitch-black deep color `RGB(3, 2.5, 3.5)`, Schlick Fresnel `F0 = 0.02`, max reflectivity `0.58`, non-periodic domain-warped FBM capillary ripples with distance attenuation).
- **Coastal Geography & Horizon Islands:** Vid Flumina opens smoothly past `z = 122..168` into jagged water-ice coastal headlands with two distant foggy Ligeia Mare islands at `(cx - 26, z = 208)` and `(cx + 32, z = 226)`.
- **Final Camera Position (`eye`):** `(cx(164.0), 1.25, 164.0)` where `canyonCenter(z) = 8.8*sin(z*0.027) + 3.4*sin(z*0.064 + 1.15) + 1.1*cos(z*0.12)`.
- **Final Camera Target (`aim`):** `(mix(canyonCenter(182.0), cx, 0.72), 1.09, 182.0)`.
- **Final Camera Span / FOV:** `span = 15.2`, `dist ≈ 18.0`, `foc = dist * W / 15.2`.
- **Lighting & Atmosphere Lock:**
  - `sun = normalize(-0.36, 0.66, 0.66)`
  - `skyTop = RGB(50, 24, 9)`, `skyBot = RGB(128, 64, 21)`, `hazeCol = RGB(118, 56, 18)`
  - `hazeDensity = 0.015`, `hazeHeightScale = 0.085`
  - `sunGlowAmt = 0.24`, `sunScreenDir = normalize(-0.22, 0.42, 0.88)`
  - Tone mapping: ACES filmic (`input gain 1.12`, vignette `1.03 - 0.26 * r^2`).
- **Recurring Scale Callback:** Semi-translucent holographic `low-poly-skyscraper.glb` (`170 m` = `1.70` units, 50-story reference, tag `91`) is packed in `skyscraper.bin` for Part 2's Ligeia Mare depth comparison (`~160–200 m` deep).
