#!/usr/bin/env bash
set -euo pipefail
missing=()
command -v ffmpeg >/dev/null && command -v ffprobe >/dev/null || missing+=(ffmpeg)
command -v g++ >/dev/null || missing+=(g++)
command -v python3 >/dev/null || missing+=(python3)
ldconfig -p 2>/dev/null | grep -q libcairo.so.2 || missing+=(libcairo2)
fc-list 2>/dev/null | grep -qi "DejaVu Sans" || [ -f /usr/share/fonts/truetype/dejavu/DejaVuSans.ttf ] || missing+=(fonts-dejavu-core)

if (( ${#missing[@]} > 0 )); then
  echo "Installing missing packages: ${missing[*]}"
  sudo apt-get update -qq
  sudo DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends "${missing[@]}"
else
  echo "All required packages already installed."
fi
