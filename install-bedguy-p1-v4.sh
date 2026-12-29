#!/usr/bin/env bash
set -euo pipefail
ZIP="${1:-$(ls -t BEDGUY_EP002_Part1_V4*.zip 2>/dev/null | head -n1)}"
if [[ -z "${ZIP:-}" || ! -f "$ZIP" ]]; then
  echo "ERROR: BEDGUY_EP002_Part1_V4*.zip not found in current directory."
  exit 1
fi
ZIP=$(realpath "$ZIP")
unzip -tq "$ZIP"
cd "$(git rev-parse --show-toplevel)"
git pull --rebase --autostash || true
rm -rf bedguy-ep002-p1-v2 bedguy-ep002-p1-v3 .github/workflows/bedguy-ep002-p1-v2.yml .github/workflows/bedguy-ep002-p1-v3.yml install.py install-bedguy-p1-v3.sh
rm -rf bedguy-ep002-p1-v4
unzip -o "$ZIP" -d .
chmod +x bedguy-ep002-p1-v4/{build,render.sh,segment.sh,assemble.sh,setup.sh} install-bedguy-p1-v4.sh
(cd bedguy-ep002-p1-v4 && sha256sum -c ASSET_SHA256SUMS && python3 clock.py | cmp - cues.json && for s in build render.sh segment.sh assemble.sh setup.sh; do bash -n "$s"; done)
git add -f bedguy-ep002-p1-v4 .github/workflows/bedguy-ep002-p1-v4.yml install-bedguy-p1-v4.sh
git add -u bedguy-ep002-p1-v2 bedguy-ep002-p1-v3 .github/workflows/bedguy-ep002-p1-v2.yml .github/workflows/bedguy-ep002-p1-v3.yml install.py install-bedguy-p1-v3.sh 2>/dev/null || true
if ! git diff --cached --quiet; then
  git commit -m "BEDGUY EP002 Part 1 V4 (Poly Haven PBR, Fresnel river water, rotating paddle wheel, wakes, staged logjam, single SFX MP4)"
fi
git push
echo "Installed V4 cleanly! Trigger 'BEDGUY EP002 PART 1 V4' in GitHub Actions after preview approval."
