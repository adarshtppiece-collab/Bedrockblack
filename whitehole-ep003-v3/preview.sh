#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
out=$(realpath -m "${1:-WHITEHOLE_EP003_V3_Preview.mp4}")
width=${WIDTH:-864}; fps=${FPS:-12}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
total=$(python3 -c 'import json,math,sys;print(math.ceil(json.load(open("timeline.json"))["audio_seconds"]*int(sys.argv[1])))' "$fps")
export CRF=20 PRESET=ultrafast ENC_THREADS=1 width fps tmp total
jobs=${JOBS:-8}
seq 0 11 | xargs -P "$jobs" -I{} bash -c 'i=$1; a=$((total*i/12)); b=$((total*(i+1)/12)); ./render.sh "$width" "$fps" "$a" "$b" "$tmp/$(printf "%02d" "$i").mp4"; echo "preview segment $i complete"' _ {}
for i in $(seq -w 0 11); do printf "file '\''%s'\''\n" "$tmp/$i.mp4"; done > "$tmp/list.txt"
ffmpeg -v error -y -f concat -safe 0 -i "$tmp/list.txt" -i narration.mp3 -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 192k -movflags +faststart "$out"
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$out")" = "$total"
