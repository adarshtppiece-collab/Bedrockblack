#!/usr/bin/env bash
set -euo pipefail
width=${1:-1920}
fps=${2:-30}
start=${3:-0}
end=${4:-$(( ($(cat frames.txt)*fps+29)/30 ))}
name=${5:-Mammalia_EP002_Part2_Tiger_V2.mp4}
./film "$width" "$fps" "$start" "$end" | ffmpeg -progress pipe:1 -nostats -loglevel error -y -f rawvideo -pix_fmt bgra -video_size "${width}x$((width*9/16))" -framerate "$fps" -i - -c:v libx264 -threads 2 -preset veryfast -crf 17 -pix_fmt yuv420p -movflags +faststart "$name"
