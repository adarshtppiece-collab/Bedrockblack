#!/bin/bash
set -euo pipefail
n=$(cat frames.txt)
i=$1
a=$((i*n/18))
b=$(((i+1)*n/18))
out=$(printf 'seg_%02d.mp4' "$i")
echo "Rendering BEDGUY V4 frames [$a,$b)"
bash render.sh 1920 30 "$a" "$b" "$out"
sha256sum "$out" > "$out.sha256"
