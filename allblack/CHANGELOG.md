# ALLBLACK Studio Changelog

## V2.0.0 — Visual Refinements + Permanent Cinematic Sound Design (Base: V1.0.0)
- **Required Engine Version:** `1.0.1` | **Audio Engine:** `1.0.0` | **Asset Library:** `1.0.0` (unchanged)
- **Visual Upgrades (`space_render.cpp`, `typography.py`, `director.py`):**
  1. **Darker natural deep space:** Lowered skybox gain (`0.30`) + steeper contrast curve (`pow(bg, 2.55)`) + delicate pinpoint starfield.
  2. **Granular particle ring surfaces:** 2D azimuthal+radial particle-grain & micro-ringlet shader replacing flat ring sheets.
  3. **Dual-lobe water-ice shader:** Sharp glassy crystal glints (`pow 115`), frosted sheen, and glacial blue-white Fresnel subsurface wrap on ice chunks; Daphnis preserved as matte dusty gray (`rough=0.88`).
  4. **Astrum-style typography:** Mobile-first sentence-case crisp white `Lato-Medium`/`Lato-Regular` (`64–72px` primary, `46–52px` secondary at 1080p); hairline amber reserved only for anchored measurement guides.
  5. **Organic curved Keeler Gap waves:** Feathered multi-harmonic wave edges + curved arc + `2,600` sculpted 3D ice chunks along leading & trailing crests.
  6. **Seamless 3-tier particle-to-ring scale bridge:** Mid-ground LOD cluster ribbon bridging local boulders to planetary rings across SEQ02/03/06/10.
- **Permanent Audio Architecture (`audio_engine.py`, `sound_cues.json`, `render_audio.py`, `allblack-render.yml`):**
  - 48 kHz stereo deterministic mixer with drop-in real WAV foley support (`allblack/assets/audio/`) + Option B physical/spectral synthesis fallbacks.
  - 29 frame-accurate cues synchronized to visual events, narration-clarity EQ pocket (`360 Hz–3.1 kHz`), `-1.5 dBFS` true-peak limiter, exact crystalline tap at `03:07.76`, and intentional complete silence at SEQ10 edge-on disappearance (`03:34.85–03:36.25`).
  - GitHub Actions renders continuous audio independently and muxes 192 kbps AAC via `ffmpeg -c:v copy` (zero video re-encoding).

## EP001 Part 2 V1 — Engine v1.0.2 + Assets v1.1.0
- **Duration:** `06:27.760` (`387.760 s`, `11,633` frames @ 30 FPS), 10 sequences (`SEQ01`–`SEQ10`).
- **Seamless Continuity:** Opens bit-for-bit from Part 1 V2's final Daphnis Keeler Gap frame (`04:29.660`) and closes on the locked backlit equinox bright-streak composition for Part 3.
- **Engine `v1.0.2` Additions (100% backwards-compatible with Part 1 V2):**
  - `render_propeller_sheet`: Granular A-ring propeller wake shader for Blériot's offset thinned troughs, compressed ridges, and collisional healing.
  - `render_equinox_ring`: July 2009 grazing-angle equinox B-ring shader with real miles-long 1.5-mile peak shadows and the 25-mile needle shadow of the 660-foot moonlet.
  - `render_backlit_streak`: Forward-scattered luminous dust veil suspended above the darkened silhouette ring plane.
- **Assets `v1.1.0`:** Added Solar System Scope Mercury albedo, cropped NASA/JPL PIA17214 Mimas (Herschel Crater) map, and reusable `sphere_uv.npz`.
- **Sound Design:** 22 frame-accurate 48 kHz stereo cues (`part2/sound_cues.json`) + intentional quiet drop at `06:21.40–06:23.10` before the backlit streak reveal.

## EP001 Part 2 V2 — Engine v1.0.3 (Zero Dead Frames + Shader & Motion Overhaul)
- **Zero Dead Frames:** Eliminated all 11 static camera stretches across `00:00 → 06:27.76` with continuous orbital drift, crane climbs, and parallax pushes.
- **Circular Sun Glow (`space_render.cpp`):** Fixed square bounding-box artifact on Equinox & backlit Sun.
- **Pale Disturbed-Ice Blériot Propeller (`space_render.cpp`, `part2/director.py`):** 4 distinct camera chapters + luminous pale compressed-ice ridges.
- **Sculpted Daphnis Ridge (`part2/director.py`):** Matte dusty shading + raking side-light eliminating white blowout.
- **Organic 9-Ridge Equinox Peaks (`space_render.cpp`, `part2/director.py`):** Replaced 5 symmetric cones with an asymmetric jagged B-ring mountain range.
- **GitHub Actions Preview Upgrade (`render.py`, `allblack-render.yml`):** Upgraded `--quality preview` to `854×480 @ 24 FPS`.

## EP001 Part 3 V1 — Engine v1.0.4 + Audio Engine v1.0.1 (Complete 3-Part Documentary)
- **Duration:** `06:56.920` (`416.920 s`, `12,508` frames @ 30 FPS), 10 sequences (`SEQ01`–`SEQ10`) with Zero Dead Frames baked in.
- **Seamless Continuity:** Opens directly on Part 2 V2's locked backlit streak finale and closes full-circle back on Part 1's opening two A-ring water-ice chunks and the Keplerian A-ring spiral.
- **Engine `v1.0.4` Additions:** `render_c_ring_ripples` (translucent C-ring seismology waves over Saturn's clouds) and `render_saturn_cutaway` (shifting internal mass waves + diffuse 60%-diameter core with no sharp boundary).
- **Audio `v1.0.1` Additions:** `cassini_hiss_pops` (April 2017 Grand Finale radio hiss + crisp dust pops at `05:37.71–05:41.28`), `impact_meteor`, and `magnetic_vapor`.

## ALLBLACK Studio v2.0.0 + EP001 V3 Master (Animation + Pipeline Complete Overhaul)
### Engine & Visual Overhaul (`Engine v2.0.0` + `world_state.py`)
- **Multiscale Ring LOD (`space_render.cpp`):** Distance-based close-range dissolution of flat ring sheets across Keeler Gap, Blériot propeller, and Equinox/backlit horizons — zero flat close-up ring floors anywhere.
- **Persistent World & Zero Popping (`world_state.py`):** Eliminated all 7 per-frame `default_rng()` calls; added dense 5,200-particle Keeler Gap, 4,200-particle Blériot sea, and 2,400-particle Backlit Finale sea.
- **Trajectory Clearance (`clear_sphere_corridor`):** Hero stones, Daphnis, and Cassini carve deterministic safety corridors so rocks never ghost through each other.
- **Accurate Jan 2017 Daphnis Streamer (`PIA21056`):** Replaced chunky comet-tail boulders with a delicate, fine-grained wispy dust streamer curving from the disturbed inner wave crest.
- **Directional Narration Sync (`02:23.12`):** Keeler Gap physically recedes on **screen-right** as narration says *"We'll leave the gap on our right."*
- **Restrained Documentary Typography:** Stripped all 28 redundant/PowerPoint labels across all 3 parts; kept only essential scientific measurements, dates, and object names.
- **Bit-Exact Cross-Part Continuity + `2.500s` End-Holds:**
  - Part 1: `269.660s` audio + `2.500s` hold = `272.160s` (`8,165` frames @ 30 FPS) → **MAD = `0.000000`** into Part 2 start.
  - Part 2: `387.760s` audio + `2.500s` hold = `390.260s` (`11,708` frames @ 30 FPS) → **MAD = `0.000000`** into Part 3 start.
  - Part 3: `416.920s` audio + `2.500s` hold = `419.420s` (`12,583` frames @ 30 FPS).
- **Zero-Downgrade Performance (`engine.py`):** Reusable `FrameBuffer` memory pool + unified water-ice PBR material constants.

### Production Pipeline Overhaul (`Pipeline v2.0.0`)
- **Decoupled Merge (`render.py`, `validate.py`):** `merge` uses pure JSON metadata + `ffprobe` — zero `cv2`, `director.py`, `engine.py`, or `space_render.so` imports on the merge runner.
- **Zero Frame Loss:** Removed `-shortest` permanently; `render_audio.py` locks WAV duration to exact `n_frames / fps` and FFmpeg pads/trims audio explicitly (`apad,atrim=0:exact_dur`) with lossless `-c:v copy`.
- **Fast Cached Environments:** Separate lightweight `requirements-render.txt` and `requirements-merge.txt` cached with `actions/cache@v5`; skips slow `apt-get` whenever `ffmpeg`/`g++` are preinstalled on `ubuntu-24.04`.
- **Complexity-Weighted Parallel Segments:** Heavy sequences automatically get fewer frames so all 20 runners finish together.
- **Automated Recovery & Storage Safety:** Built-in `recovery_run_id` workflow input (`check_segments.py` re-renders only missing/corrupted segments), `recover_local.sh` Codespaces fallback, 1-day retention + safe post-merge cleanup of current run's intermediate segment artifacts, Node 24 native actions (`checkout@v6`, `upload-artifact@v6`, `download-artifact@v7`), and `GITHUB_STEP_SUMMARY` performance telemetry.
