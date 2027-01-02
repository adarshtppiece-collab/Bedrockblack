#!/usr/bin/env bash
set -euo pipefail
fps=30;w=1920;name=ECONOVA_EP006_Part1_V6
if [[ ${1:-} == preview ]];then fps=10;w=640;name=${name}_Preview;fi
: > order.txt
for i in {0..11};do
 p=$(printf "seg%02d" "$i")
 sha256sum -c "$p.sha"
 n=$((450*fps*(i+1)/12-450*fps*i/12))
 [[ $(ffprobe -v error -select_streams v -show_entries stream=nb_frames -of csv=p=0 "$p.mp4") == "$n" ]]
 echo "file '$p.mp4'" >>order.txt
done
/usr/bin/python3 sound.py
ffmpeg -v error -y -f concat -safe 0 -i order.txt -i fx.wav -map 0:v -map 1:a -c:v copy -c:a aac -b:a 256k -movflags +faststart "$name.mp4"
/usr/bin/python3 verify.py "$name.mp4" "$w" "$fps"
