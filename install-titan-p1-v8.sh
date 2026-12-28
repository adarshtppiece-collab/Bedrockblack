#!/usr/bin/env bash
set -euo pipefail
ZIP="${1:-$(ls -t WHITEHOLE_EP002_Part1_V8*.zip 2>/dev/null | head -n1)}"
if [[ -z "${ZIP:-}" || ! -f "$ZIP" ]]; then
  echo "ERROR: WHITEHOLE_EP002_Part1_V8*.zip not found in current directory."
  exit 1
fi
ZIP=$(realpath "$ZIP")
unzip -tq "$ZIP"
cd "$(git rev-parse --show-toplevel)"
git pull --rebase --autostash || true
# Cleanly replace obsolete Part 1 V7 while preserving Parts 2 & 3 and unrelated projects
rm -rf titan-ep002-p1-v7 .github/workflows/titan-ep002-p1-v7.yml install-titan-p1-v7.sh
rm -rf titan-ep002-p1-v8
unzip -o "$ZIP" -d .
chmod +x titan-ep002-p1-v8/{build,render.sh,assemble.sh,setup.sh} install-titan-p1-v8.sh
(cd titan-ep002-p1-v8 && sha256sum -c ASSET_SHA256SUMS && sha256sum -c APPROVED_HUYGENS_SHA256 && for script in build render.sh assemble.sh setup.sh; do bash -n "$script"; done)
git add -f titan-ep002-p1-v8 .github/workflows/titan-ep002-p1-v8.yml install-titan-p1-v8.sh
git add -u titan-ep002-p1-v7 .github/workflows/titan-ep002-p1-v7.yml install-titan-p1-v7.sh 2>/dev/null || true
if ! git diff --cached --quiet; then
  git commit -m "WHITE HOLE EP002 Titan Part 1 V8 (cinematic overhaul, protected golden disk, verified Part 2 continuity)"
fi
git push
echo "Installed V8 cleanly! Trigger 'WHITE HOLE EP002 Titan Part 1 V8' in GitHub Actions after preview approval."
