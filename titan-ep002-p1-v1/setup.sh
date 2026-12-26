#!/usr/bin/env bash
set -euo pipefail
missing=()
command -v ffmpeg >/dev/null && command -v ffprobe >/dev/null || missing+=(ffmpeg)
command -v g++ >/dev/null || missing+=(g++)
command -v python3 >/dev/null || missing+=(python3)
command -v node >/dev/null && command -v npm >/dev/null || missing+=(nodejs npm)
ldconfig -p 2>/dev/null | grep -q libcairo.so.2 || missing+=(libcairo2)
fc-list 2>/dev/null | grep -qi "DejaVu Sans" || [ -f /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf ] || missing+=(fonts-dejavu-core)

if (( ${#missing[@]} > 0 )); then
  sudo apt-get update -qq
  sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends "${missing[@]}"
fi

if ! command -v gltf-transform >/dev/null 2>&1; then
  if command -v npm >/dev/null 2>&1; then
    npm install -g --silent @gltf-transform/cli @gltf-transform/core @gltf-transform/extensions draco3dgltf || true
  fi
fi
python3 -c "import PIL, numpy" 2>/dev/null || pip3 install --quiet --break-system-packages pillow numpy || true
