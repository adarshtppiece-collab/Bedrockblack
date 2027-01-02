#!/usr/bin/env bash
set -euo pipefail
i=$1
[[ $i =~ ^([0-9]|1[01])$ ]]
w=1920; fps=30; crf=17; preset=veryfast
if [[ ${2:-} == preview ]]; then w=640; fps=10; crf=21; preset=veryfast;fi
a=$((450*fps*i/12)); b=$((450*fps*(i+1)/12))
out=$(printf "seg%02d" "$i")
/usr/bin/python3 director.py "$w" "$fps" "$a" "$b" | ffmpeg -v error -y -f rawvideo -pix_fmt bgra -s "${w}x$((w*9/16))" -r "$fps" -i - -threads 2 -pix_fmt yuv420p -c:v libx264 -crf "$crf" -preset "$preset" -video_track_timescale 90000 "$out.tmp.mp4"
[[ $(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "$out.tmp.mp4") == $((b-a)) ]]
mv "$out.tmp.mp4" "$out.mp4"
sha256sum "$out.mp4" > "$out.sha"
