#!/usr/bin/env bash
set -euo pipefail
if ! (command -v g++ && command -v ffmpeg && /usr/bin/python3 -c 'import cairo,numpy' && fc-match 'DejaVu Sans' | grep -q DejaVuSans);then
 sudo apt-get update -qq
 sudo apt-get install -y -qq --no-install-recommends g++ ffmpeg python3-cairo python3-numpy fonts-dejavu-core fontconfig
fi
sha256sum -c manifest
/usr/bin/python3 clock.py | cmp - cues.json
g++ -O3 -march=x86-64 -std=c++17 -shared -fPIC raster.cpp -o raster.so
