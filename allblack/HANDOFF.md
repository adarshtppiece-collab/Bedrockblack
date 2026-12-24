# ALLBLACK Studio v2.0.0 — EP001 V3 Master Handoff

- **Engine Version:** `2.0.0` | **Audio Engine:** `1.0.1` | **Asset Library:** `1.1.0` (14 verified assets)
- **All 3 Parts Installed & Verified (`validate.py ep001 all`):**
  - `ep001/part1` (`V3`, `269.660s` audio + `2.500s` hold = `272.160s`, `8,165` frames @ 30 FPS)
  - `ep001/part2` (`V3`, `387.760s` audio + `2.500s` hold = `390.260s`, `11,708` frames @ 30 FPS)
  - `ep001/part3` (`V2`, `416.920s` audio + `2.500s` hold = `419.420s`, `12,583` frames @ 30 FPS)
  - **Combined Documentary Runtime:** `18:01.840` (`32,456` frames @ 30 FPS, bit-exact `MAD = 0.000000` boundaries)
- **GitHub Actions Workflow:** `.github/workflows/allblack-render.yml`
  - Supports `part1`, `part2`, `part3`, `both`, and `all` (with automatic exact-frame-locked 48 kHz WAV + 192 kbps AAC muxing for every part!)
  - Supports `recovery_run_id` merge-only recovery + `bash allblack/tools/recover_local.sh` Codespaces fallback.
