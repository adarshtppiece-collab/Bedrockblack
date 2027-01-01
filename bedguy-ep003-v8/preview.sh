#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
bash setup.sh
bash build
mkdir -p review_parts
N=3809
export N
seq 0 23 | xargs -P "${WORKERS:-8}" -I '{}' bash -c 'set -euo pipefail; i=$1; a=$((N*i/24)); b=$((N*(i+1)/24)); name=$(printf "%02d" "$i"); ./film 854 6 "$a" "$b" | ffmpeg -hide_banner -loglevel error -threads 1 -f rawvideo -pixel_format bgra -video_size 854x480 -framerate 6 -i - -an -c:v libx264 -threads 1 -preset veryfast -crf 23 -pix_fmt yuv420p -y "review_parts/$name.mp4"' _ '{}'
list=$(mktemp)
trap 'rm -f "$list" review_sfx.wav' EXIT
for i in $(seq 0 23); do
 f=$(printf 'review_parts/%02d.mp4' "$i")
 test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$f")" = "$((N*(i+1)/24-N*i/24))"
 printf "file '%s'\n" "$(realpath "$f")" >> "$list"
done
python3 sound.py review_sfx.wav
ffmpeg -v error -y -f concat -safe 0 -i "$list" -i review_sfx.wav -map 0:v -map 1:a -c:v copy -af apad -t 634.833333 -c:a aac -b:a 192k -ar 48000 -movflags +faststart BEDGUY_EP003_V8_Preview.mp4
