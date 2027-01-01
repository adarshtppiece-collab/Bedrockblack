#!/usr/bin/env bash
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
git pull --ff-only
zip=${1:-$(find . -maxdepth 1 -type f -iname 'BEDGUY_EP003_V8*.zip' -printf '%T@ %p\n' | sort -nr | head -1 | cut -d' ' -f2-)}
test -f "$zip"
unzip -tq "$zip"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
unzip -q "$zip" -d "$tmp"
(cd "$tmp/bedguy-ep003-v8" && sha256sum -c ASSET_SHA256SUMS && for f in setup.sh build segment.sh assemble.sh preview.sh; do bash -n "$f"; done)
rm -rf bedguy-ep003-v8
cp -a "$tmp/bedguy-ep003-v8" .
mkdir -p .github/workflows
cp "$tmp/.github/workflows/bedguy-ep003-v8.yml" .github/workflows/
cp "$tmp/install-bedguy-ep003-v8.sh" .
git add -f bedguy-ep003-v8 .github/workflows/bedguy-ep003-v8.yml install-bedguy-ep003-v8.sh
git diff --cached --quiet || git commit -m "BEDGUY EP003 V8 ground-up rebuild"
git push
echo "Installed BEDGUY EP003 V8. Dispatch manually in GitHub Actions after preview approval."
