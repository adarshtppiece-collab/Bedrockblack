#!/usr/bin/env bash
set -euo pipefail
arg=${1:-}
if [[ -z "$arg" ]]; then arg=$(find . -maxdepth 1 -type f -name 'WHITEHOLE_EP003_V3*.zip' -printf '%T@ %p\n' | sort -nr | head -1 | cut -d' ' -f2-); fi
[[ -n "$arg" && -f "$arg" ]] || { echo "Pass downloaded V3 ZIP."; exit 1; }
zip=$(realpath "$arg"); root=$(git rev-parse --show-toplevel); cd "$root"
[[ $(git branch --show-current) == main ]] || { echo "Switch to main."; exit 1; }
git diff --quiet && git diff --cached --quiet || { echo "Commit tracked edits before install."; exit 1; }
git pull --ff-only origin main
tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
unzip -tq "$zip"; unzip -q "$zip" -d "$tmp"
p=whitehole-ep003-v3; w=.github/workflows/whitehole-ep003-v3.yml; i=install-whitehole-ep003-v3.sh
(cd "$tmp/$p" && sha256sum -c ASSET_SHA256SUMS && for f in build setup.sh render.sh preview.sh segment.sh assemble.sh; do bash -n "$f"; done)
for f in "$p" "$w" "$i"; do
  if [[ -e "$f" ]]; then diff -qr "$f" "$tmp/$f" || { echo "Existing V3 differs; preserved $f"; exit 1; }; fi
done
git rm -r --ignore-unmatch -- whitehole-ep003-v2 .github/workflows/whitehole-ep003-v2.yml install-whitehole-ep003-v2.sh
mkdir -p .github/workflows; cp -R "$tmp/$p" .; cp "$tmp/$w" "$w"; cp "$tmp/$i" "$i"
chmod +x "$p"/{build,setup.sh,render.sh,preview.sh,segment.sh,assemble.sh} "$i"
git add -f -- "$p" "$w" "$i"
if ! git diff --cached --quiet; then git commit -m "WHITE HOLE EP003 V3 cinematic rebuild"; fi
git push origin main
echo 'Installed V3. Dispatch WHITE HOLE EP003 V3 — Light-year under GitHub Actions.'
