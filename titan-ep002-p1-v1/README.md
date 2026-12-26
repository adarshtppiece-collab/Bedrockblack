# WHITE HOLE — EP002 Part 1 (V4 Cinematic Overhaul): What Lies Beneath Titan's Alien Seas?

Complete V4 cinematic overhaul using custom C++17 PBR + volumetric software renderer (`film.cpp`), official NASA Cassini-Huygens GLB assets (Draco-decompressed automatically in CI via `preprocess_assets.py`), NASA Saturn albedo & radial ring profile (`saturn_globe.bin`, `saturn_rings.bin`), 4K/2K PBR terrain maps (`mountainside_4k`, `rock_ground_4k`, `Rock045`, `Rock051`), word-level Whisper timestamp sync (`11,055` frames / `6:08.50` @ 30 FPS), procedural Titan soundscape (`sound.py`), and fast 16-segment x 4-core GitHub Actions rendering with automatic artifact cleanup.

## GitHub Codespaces & Actions Production Render (1080p 30 FPS)
1. Optional: drop `narration.mp3` (or `.wav` / `.m4a`) into `titan-ep002-p1-v1/` and set `narration: true`.
2. Open **Actions -> WHITE HOLE EP002 Titan Part 1 V4 -> Run workflow**
3. Select `Full 1080p` and click **Run workflow**.
4. Download `WHITE_HOLE-Titan-EP002-P1-V4-Full` (`1920x1080`, `30 FPS`, exact `11,055` frames, H.264 CRF 17, `yuv420p`).
