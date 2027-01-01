#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
id=${1:?segment ID 0–23}
[[ "$id" =~ ^[0-9]+$ ]] && ((id>=0&&id<24))
n=$(cat frames.txt); a=$((n*id/24)); b=$((n*(id+1)/24))
file=$(printf 'seg_%02d.mp4' "$id")
./film 1920 30 "$a" "$b" | ffmpeg -hide_banner -loglevel error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r 30 -i - -an -c:v libx264 -preset fast -crf 17 -pix_fmt yuv420p -movflags +faststart "$file"
count=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$file")
test "$count" = "$((b-a))"
sha256sum "$file" > "$file.sha256"
