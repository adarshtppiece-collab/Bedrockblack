#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
if ! command -v g++ >/dev/null || ! command -v ffmpeg >/dev/null || ! python3 -c 'import numpy, scipy, PIL' >/dev/null 2>&1 || ! ldconfig -p | grep -F 'libcairo.so.2' >/dev/null; then
  sudo apt-get update -qq
  sudo apt-get install -y -qq g++ ffmpeg libcairo2 python3-numpy python3-scipy python3-pil
fi
python3 - <<'PY'
from PIL import Image
from pathlib import Path
for n in ['earth','night']:
 p=Path('data')/n
 im=Image.open(p.with_suffix('.jpg')).convert('RGB').resize((4096,2048))
 p.with_suffix('.rgb').write_bytes(im.tobytes())
PY
python3 clock.py >/dev/null
