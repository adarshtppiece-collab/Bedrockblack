# MAMMALIA EP003 — Part 1 V4 Asset Fix

Targeted revision of V4, not V5. Existing timestamps, cues, camera, scenes, eel rig, all other fish, flora and rocks are preserved byte-for-byte. Only goldfish and the three timber model files were replaced; renderer uses true UV textures on these four named assets only.

## Install
Upload this ZIP to your repo using the Codespaces file explorer, then run:
```bash
ZIP="$(find . -maxdepth 2 -type f -iname 'Mammalia_EP003_P1_V4_SFXOnly*.zip' -printf '%T@ %p\n' | sort -nr | head -n1 | cut -d' ' -f2-)"
unzip -o "$ZIP" install-mammalia-ep003-p1-v4-assetfix.sh
bash install-mammalia-ep003-p1-v4-assetfix.sh "$ZIP"
```
Run **MAMMALIA EP003 PART 1 V4 SFX ONLY** in GitHub Actions after approving the preview. 24 independent segments, 1080p30 with original SFX only; add narration externally. The previous V4 directory and workflow remain available.

The five source UV textures are 2048×2048 RGBA maps, stored in compact downloadable ZIP. No external asset downloads are needed.
