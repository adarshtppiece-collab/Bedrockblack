#!/usr/bin/env bash
set -euo pipefail
width=${1:-1920}
fps=${2:-30}
start=${3:-0}
end=${4:-$(( ($(cat frames.txt)*fps+29)/30 ))}
name=${5:-WHITE_HOLE_EP002_Part1_Titan_V10.mp4}

total=$((end - start))
cores=$(nproc 2>/dev/null || echo 2)
workers=${WORKERS:-$(( cores > 4 ? 4 : cores ))}
(( workers >= 1 && workers <= cores )) || { echo "Invalid worker count"; exit 1; }
if (( total < workers * 15 )); then workers=1; fi

if (( workers == 1 )); then
  ./film "$width" "$fps" "$start" "$end" | \
    ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -video_size "${width}x$((width*9/16))" \
    -framerate "$fps" -i - -c:v libx264 -threads 2 -preset "${PRESET:-superfast}" -crf "${CRF:-17}" -pix_fmt yuv420p -movflags +faststart "$name"
  test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$name")" = "$total"
  exit 0
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

pids=()
: > "$tmp/list.txt"
for ((w=0; w<workers; w++)); do
  s=$(( start + total * w / workers ))
  e=$(( start + total * (w + 1) / workers ))
  part="$tmp/sub_$(printf %02d "$w").mp4"
  echo "file '$part'" >> "$tmp/list.txt"
  (
    ./film "$width" "$fps" "$s" "$e" | \
      ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -video_size "${width}x$((width*9/16))" \
      -framerate "$fps" -i - -c:v libx264 -threads 1 -preset "${PRESET:-superfast}" -crf "${CRF:-17}" -pix_fmt yuv420p "$part"
  ) &
  pids+=($!)
done

for pid in "${pids[@]}"; do
  wait "$pid"
done

ffmpeg -loglevel error -y -f concat -safe 0 -i "$tmp/list.txt" -c copy -movflags +faststart "$name"

test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$name")" = "$total"
