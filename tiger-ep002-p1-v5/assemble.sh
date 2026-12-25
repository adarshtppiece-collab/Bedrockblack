#!/usr/bin/env bash
set -euo pipefail
dir=$(realpath "$1")
: > inputs.txt
for i in {00..23}; do
  test -s "$dir/p$i.mp4"
  echo "file '$dir/p$i.mp4'" >> inputs.txt
done

voice=""
if [[ "${INCLUDE_NARRATION:-false}" == true ]]; then
  for file in narration.{wav,mp3,m4a}; do
    if [[ -s "$file" ]]; then voice="$file"; break; fi
  done
  if [[ -z "$voice" ]]; then
    echo "Narration was requested but no narration.wav, narration.mp3 or narration.m4a exists." >&2
    exit 1
  fi
fi
if [[ "${FOREST_SOUND:-true}" == true ]]; then
  test -s forest.wav
  if [[ -n "$voice" ]]; then
    audio=(-i forest.wav -i "$voice" -filter_complex '[1:a]volume=0.55[bed];[2:a:0][bed]amix=inputs=2:normalize=0:duration=longest,alimiter=limit=0.95:latency=1,apad[a]' -map 0:v -map '[a]')
  else
    audio=(-i forest.wav -map 0:v -map 1:a:0 -af apad)
  fi
elif [[ -n "$voice" ]]; then
  audio=(-i "$voice" -map 0:v -map 1:a:0 -af apad)
else
  audio=(-map 0:v -an)
fi
ffmpeg -v error -y -f concat -safe 0 -i inputs.txt "${audio[@]}" -t "$(python3 -c 'print(int(open("frames.txt").read())/30)')" -c:v copy -c:a aac -b:a 192k -movflags +faststart "$2"
