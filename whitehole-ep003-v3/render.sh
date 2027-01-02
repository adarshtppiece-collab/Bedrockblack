#!/usr/bin/env bash
set -euo pipefail
width=${1:-1920}
fps=${2:-30}
start=${3:-0}
end=${4:-16950}
out=${5:-segment.mp4}
[ "$width" -eq "$((width/32*32))" ] && [ "$fps" -gt 0 ] && [ "$start" -ge 0 ] && [ "$end" -gt "$start" ]
./film "$width" "$fps" "$start" "$end" | ffmpeg -hide_banner -loglevel error -y -f rawvideo -pix_fmt bgra -video_size "${width}x$((width*9/16))" -framerate "$fps" -i - -an -c:v libx264 -threads "${ENC_THREADS:-1}" -preset "${PRESET:-veryfast}" -crf "${CRF:-17}" -pix_fmt yuv420p -movflags +faststart "$out"
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$out")" = "$((end-start))"
