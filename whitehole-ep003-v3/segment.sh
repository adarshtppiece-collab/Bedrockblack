#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
i=${1:?segment index 0-11}
[[ "$i" =~ ^([0-9]|1[01])$ ]]
total=$(cat frames.txt)
a=$((total*i/12)); b=$((total*(i+1)/12))
mkdir -p segments
CRF=17 PRESET=veryfast ENC_THREADS=2 ./render.sh 1920 30 "$a" "$b" "segments/segment_$(printf '%02d' "$i").mp4"
