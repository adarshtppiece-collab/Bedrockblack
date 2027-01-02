#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
total=$(cat frames.txt)
: > segments/list.txt
for i in $(seq 0 11); do
 name=segment_$(printf '%02d' "$i").mp4
 a=$((total*i/12));b=$((total*(i+1)/12))
 test -s "segments/$name"
 test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "segments/$name")" = "$((b-a))"
 test "$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate -of csv=p=0 "segments/$name")" = "1920,1080,30/1"
 printf "file '%s'\n" "$name" >> segments/list.txt
done
ffmpeg -v error -y -f concat -safe 0 -i segments/list.txt -i narration.mp3 -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 192k -movflags +faststart WHITEHOLE_EP003_V3_Final.mp4
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 WHITEHOLE_EP003_V3_Final.mp4)" = "$total"
ffprobe -v error -show_entries stream=codec_name,width,height,r_frame_rate,nb_frames,duration -of json WHITEHOLE_EP003_V3_Final.mp4
