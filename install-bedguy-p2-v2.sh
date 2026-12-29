#!/usr/bin/env bash
set -euo pipefail
ZIP="${1:-$(ls -t BEDGUY_EP002_Part2_V2*.zip 2>/dev/null | head -n1)}"
if [[ -z "${ZIP:-}" || ! -f "$ZIP" ]]; then
  echo "ERROR: BEDGUY_EP002_Part2_V2*.zip not found in current directory."
  exit 1
fi
ZIP=$(realpath "$ZIP")
unzip -tq "$ZIP"
cd "$(git rev-parse --show-toplevel)"
git pull --rebase --autostash || true
# Preserve bedguy-ep002-p1-v4/ and its workflow 100% untouched; replace only obsolete Part 2 V1 files
rm -rf bedguy-ep002-p2-v1 .github/workflows/bedguy-ep002-p2-v1.yml .github/workflows/bedguy-ep002-combined-v1.yml install-bedguy-p2-v1.sh
rm -rf bedguy-ep002-p2-v2
unzip -o "$ZIP" -d .
chmod +x bedguy-ep002-p2-v2/{build,render.sh,segment.sh,assemble.sh,setup.sh} install-bedguy-p2-v2.sh
(cd bedguy-ep002-p2-v2 && sha256sum -c ASSET_SHA256SUMS && python3 clock.py | cmp - cues.json && for s in build render.sh segment.sh assemble.sh setup.sh; do bash -n "$s"; done)
git add -f bedguy-ep002-p2-v2 .github/workflows/bedguy-ep002-p2-v2.yml install-bedguy-p2-v2.sh
git add -u bedguy-ep002-p2-v1 .github/workflows/bedguy-ep002-p2-v1.yml .github/workflows/bedguy-ep002-combined-v1.yml install-bedguy-p2-v1.sh 2>/dev/null || true
if ! git diff --cached --quiet; then
  git commit -m "BEDGUY EP002 Part 2 V2 (volumetric salt wedge, chevron Wax Lake Delta, enclosed hydro cutaway, 24-seg SFX MP4)"
fi
git push
echo "Installed Part 2 V2 cleanly! Part 1 V4 untouched. Trigger 'BEDGUY EP002 PART 2 V2' in GitHub Actions after preview approval."
