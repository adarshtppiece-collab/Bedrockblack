#!/usr/bin/env bash
set -euo pipefail
ZIP=$(realpath "${1:?Pass the downloaded V5 ZIP filename}")
test -f "$ZIP"
unzip -tq "$ZIP"
cd "$(git rev-parse --show-toplevel)"
if [[ -n "$(git status --porcelain --untracked-files=no)" ]]; then
  echo "Tracked worktree changes exist. Commit or stash those changes first."; exit 1
fi
git pull --ff-only
python3 - "$ZIP" <<'PYZIP'
import sys,zipfile,pathlib
with zipfile.ZipFile(sys.argv[1]) as z:
  for m in z.infolist():
    p=pathlib.PurePosixPath(m.filename)
    if p.is_absolute() or '..' in p.parts: raise SystemExit('Unsafe path: '+m.filename)
    if not (m.filename.startswith('titan-ep002-p2-v5/') or m.filename in {'.github/workflows/titan-ep002-p2-v5.yml','install-titan-p2-v5.sh'}):
      raise SystemExit('Unexpected archive path: '+m.filename)
  z.extractall('.')
PYZIP
chmod +x titan-ep002-p2-v5/{build,render.sh,assemble.sh,setup.sh} install-titan-p2-v5.sh
(cd titan-ep002-p2-v5 && sha256sum -c ASSET_SHA256SUMS && for script in build render.sh assemble.sh setup.sh; do bash -n "$script"; done)
git add -f titan-ep002-p2-v5/frames.txt titan-ep002-p2-v5/timeline.json
git add -f titan-ep002-p2-v5 .github/workflows/titan-ep002-p2-v5.yml install-titan-p2-v5.sh
if ! git diff --cached --quiet; then git commit -m "WHITE HOLE EP002 Titan Part 2 V5"; fi
git push
echo "Installed. Run WHITE HOLE EP002 Titan Part 2 V5 only after preview approval."
