#!/usr/bin/env bash
set -euo pipefail
# Support explicit path OR auto-detect newest Android duplicate filename (e.g. "Mammalia_EP003_P2_V2_SFXOnly (1).zip")
if [[ -n "${1:-}" ]]; then
  ZIP="$1"
else
  ZIP="$(find . -maxdepth 2 -type f -iname 'Mammalia_EP003_P2_V2_SFXOnly*.zip' -printf '%T@ %p\n' 2>/dev/null | sort -nr | head -n1 | cut -d' ' -f2- || true)"
fi
if [[ -z "${ZIP:-}" || ! -f "$ZIP" ]]; then
  echo "ERROR: Mammalia_EP003_P2_V2_SFXOnly*.zip not found in current directory."
  exit 1
fi
ZIP="$(realpath "$ZIP")"
echo "Installing Part 2 V2 from: $ZIP"
unzip -tq "$ZIP"
cd "$(git rev-parse --show-toplevel)"
git pull --rebase --autostash
rm -rf mammalia-ep003-p2-v2
unzip -o "$ZIP" -d .
chmod +x mammalia-ep003-p2-v2/{build,render.sh,segment.sh,assemble.sh,setup.sh} install-mammalia-ep003-p2-v2-sfxonly.sh
(cd mammalia-ep003-p2-v2 && sha256sum -c ASSET_SHA256SUMS && python3 clock.py | cmp - cues.json && for s in build render.sh segment.sh assemble.sh setup.sh; do bash -n "$s"; done)
git add -f mammalia-ep003-p2-v2 .github/workflows/mammalia-ep003-p2-v2-sfxonly.yml install-mammalia-ep003-p2-v2-sfxonly.sh
if ! git diff --cached --quiet; then
  git commit -m "MAMMALIA EP003 Part 2 V2 SFX-only redundant text removal"
fi
git push
echo "Installed MAMMALIA EP003 Part 2 V2 cleanly! Trigger 'MAMMALIA EP003 PART 2 V2 TEXT FIX SFX ONLY' in GitHub Actions."
