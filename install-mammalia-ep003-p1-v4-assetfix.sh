#!/usr/bin/env bash
set -euo pipefail
# Support explicit path OR auto-detect newest Android duplicate filename (e.g. "Mammalia_EP003_P1_V4 (1).zip")
if [[ -n "${1:-}" ]]; then
  ZIP="$1"
else
  ZIP="$(find . -maxdepth 2 -type f -iname 'Mammalia_EP003_P1_V4_SFXOnly*.zip' -printf '%T@ %p\n' 2>/dev/null | sort -nr | head -n1 | cut -d' ' -f2- || true)"
fi
if [[ -z "${ZIP:-}" || ! -f "$ZIP" ]]; then
  echo "ERROR: Mammalia_EP003_P1_V4_SFXOnly*.zip not found in current directory."
  exit 1
fi
ZIP="$(realpath "$ZIP")"
echo "Installing from: $ZIP"
unzip -tq "$ZIP"
cd "$(git rev-parse --show-toplevel)"
git pull --rebase --autostash
rm -rf mammalia-ep003-p1-v4-assetfix
unzip -o "$ZIP" -d .
chmod +x mammalia-ep003-p1-v4-assetfix/{build,render.sh,segment.sh,assemble.sh,setup.sh} install-mammalia-ep003-p1-v4-assetfix.sh
(cd mammalia-ep003-p1-v4-assetfix && sha256sum -c ASSET_SHA256SUMS && python3 clock.py | cmp - cues.json && for s in build render.sh segment.sh assemble.sh setup.sh; do bash -n "$s"; done)
git add -f mammalia-ep003-p1-v4-assetfix .github/workflows/mammalia-ep003-p1-v4-assetfix.yml install-mammalia-ep003-p1-v4-assetfix.sh
if ! git diff --cached --quiet; then
  git commit -m "MAMMALIA EP003 Part 1 V4 continuity and SFX-only output"
fi
git push
echo "Installed MAMMALIA EP003 Part 1 V4 cleanly! Trigger 'MAMMALIA EP003 PART 1 V4 SFX ONLY' in GitHub Actions."
