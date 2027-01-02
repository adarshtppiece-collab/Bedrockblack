# WHITE HOLE EP003 V3
## Install from Android / Codespaces (repository root)
Upload `WHITEHOLE_EP003_V3.zip` to the repository's Codespace. Then paste:
```bash
z=$(find . -maxdepth 1 -type f -name 'WHITEHOLE_EP003_V3*.zip' -printf '%T@ %p\n' | sort -nr | head -1 | cut -d' ' -f2-); test -n "$z" && unzip -p "$z" install-whitehole-ep003-v3.sh > /tmp/install-whitehole-ep003-v3.sh && bash /tmp/install-whitehole-ep003-v3.sh "$z"
```
This verifies the ZIP/assets, replaces only this episode's V2 files/workflow, commits and pushes to `main`. Existing tracked edits are protected.

Only after approving the preview, dispatch **WHITE HOLE EP003 V3 — Light-year** under GitHub Actions. Twelve independent 1080p30 segments, up to 12 concurrent runners; assembly verifies every frame count and stream format, then uploads final H.264 CRF17 / AAC192 (`WHITEHOLE_EP003_V3_Final.mp4`).

Local build: `bash setup.sh && bash build`; preview: `bash preview.sh` (default 864x486, 12 fps). Actual audio clock 564.845688s; production 16946 frames.
