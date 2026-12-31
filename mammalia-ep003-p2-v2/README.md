# MAMMALIA EP003 — Part 2 V2 (SFX Only)

Continuous second segment of MAMMALIA EP003 (12,844 frames, 428.133s @ 30fps, 1920x1080, H.264/AAC SFX-only). Begins pixel-identically on Part 1 V4's final frame (frame 9909).

## Android / Codespaces One-Command Install
Upload `Mammalia_EP003_P2_V2_SFXOnly.zip` to your repository in Codespaces, then run:
```bash
ZIP="$(find . -maxdepth 2 -type f -iname 'Mammalia_EP003_P2_V2_SFXOnly*.zip' -printf '%T@ %p\n' | sort -nr | head -n1 | cut -d' ' -f2-)"
unzip -o "$ZIP" install-mammalia-ep003-p2-v2-sfxonly.sh
bash install-mammalia-ep003-p2-v2-sfxonly.sh "$ZIP"
```
Then trigger **MAMMALIA EP003 PART 2 V2 SFX ONLY** in GitHub Actions. Part 1 files and workflows are preserved untouched.
