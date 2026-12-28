#!/usr/bin/env bash
set -euo pipefail
zip=$(realpath "${1:?Pass V10 archive}")
unzip -tq "$zip"
cd "$(git rev-parse --show-toplevel)"
[[ $(git branch --show-current) == main ]] || { echo "Switch to main first"; exit 1; }
git diff --cached --quiet || { echo "Commit staged work first"; exit 1; }
git pull --ff-only origin main
p=titan-ep002-p1-v10
w=.github/workflows/$p.yml
i=install-titan-p1-v10.sh
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
unzip -q "$zip" -d "$tmp"
(cd "$tmp/$p" && sha256sum -c ASSET_SHA256SUMS && sha256sum -c APPROVED_HUYGENS_SHA256 && python3 clock.py && test "$(cat frames.txt)" = 16598 && for f in build setup.sh assemble.sh render.sh; do bash -n "$f"; done)
for f in "$p" "$w" "$i"; do
  test -e "$tmp/$f"
  if [[ -e "$f" ]]; then diff -qr "$f" "$tmp/$f" || { echo "Existing V10 differs. Preserved $f"; exit 1; }; fi
done
mkdir -p .github/workflows
cp -R "$tmp/$p" .
cp "$tmp/$w" "$w"
cp "$tmp/$i" "$i"
chmod +x "$p"/{build,setup.sh,render.sh,assemble.sh} "$i"
git add -f -- "$p" "$w" "$i"
if ! git diff --cached --quiet; then git commit -m "WHITE HOLE Titan Part 1 V10 continuous descent"; fi
git push origin main
echo "Installed WHITE HOLE EP002 Titan Part 1 V10. Render only after preview approval."
