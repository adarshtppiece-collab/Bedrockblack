#!/usr/bin/env bash
set -euo pipefail
n=$(cat frames.txt)
i=$1
segs=24
a=$(( i * n / segs ))
b=$(( (i + 1) * n / segs ))
out=$(printf 'seg_%02d.mp4' "$i")
echo "Rendering MAMMALIA EP003 Part 2 V2 frames [$a, $b) / $n (abs [$((9910+a)), $((9910+b))))"
bash render.sh 1920 30 "$a" "$b" "$out"
expected=$(( b - a ))
actual=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$out")
[[ "$actual" == "$expected" ]] || { echo "Frame mismatch seg $i: $actual != $expected" >&2; exit 1; }
sha256sum "$out" > "$out.sha256"
