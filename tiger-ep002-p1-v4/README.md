# Mammalia • EP002 Tiger • Part 1 V4

Upload `TigerP1V4.zip` at repository root on `main`. In Codespaces run:

    git pull --ff-only && unzip -p TigerP1V4.zip install-tiger-v4.sh | bash -s -- TigerP1V4.zip

Select **Mammalia EP002 Tiger Part 1 V4** in Actions. Choose **Motion review** or **Full 1080p**.

### V4 Pipeline Improvements
- **Fast headless setup:** `setup.sh` checks each package individually and only installs missing ones with `--no-install-recommends` (finishes in seconds on `ubuntu-24.04`).
- **Fast-fail timeouts:** Parallel render jobs are capped at `20 min` (down from `70 min`) and assembly at `15 min` so a stalled runner never burns free Actions minutes.
- **500 MB storage quota protection:** All artifacts use `retention-days: 1`, and an automatic post-assemble cleanup step deletes all 24 intermediate `tiger-v4-segment-*` artifacts once `Mammalia_EP002_Part1_Tiger_V4.mp4` is uploaded.
- **Exact Part 1 sync & CC0 assets:** Keeps all 5 CC0 binary assets (`tiger.bin`, `animated_deer.bin`, `wood.bin`, `blade.bin`, `tree.bin`) and exact 99.81% Whisper-aligned `timestamps.txt` across all 114 cues (`12,699` frames @ 30fps).

Copy `CREDITS.md` into your video description.
