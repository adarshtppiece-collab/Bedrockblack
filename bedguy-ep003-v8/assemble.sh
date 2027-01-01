#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
parts=${1:-parts}; out=${2:-BEDGUY_EP003_V8.mp4}
n=$(cat frames.txt); list=$(mktemp)
trap 'rm -f "$list"' EXIT
for id in $(seq 0 23); do
 file=$(printf 'seg_%02d.mp4' "$id")
 test -s "$parts/$file"; test -s "$parts/$file.sha256"
 (cd "$parts" && sha256sum -c "$file.sha256")
 actual=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$parts/$file")
 test "$actual" = "$((n*(id+1)/24-n*id/24))"
 printf "file '%s'\n" "$(realpath "$parts/$file")" >> "$list"
done
python3 sound.py sfx.wav
duration=$(python3 -c "print($n/30)")
ffmpeg -hide_banner -loglevel error -y -f concat -safe 0 -i "$list" -i sfx.wav -map 0:v:0 -map 1:a:0 -c:v copy -af apad -t "$duration" -c:a aac -b:a 192k -ar 48000 -movflags +faststart "$out"
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$out")" = "$n"
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames,duration -of json "$out"
rm -f sfx.wav
