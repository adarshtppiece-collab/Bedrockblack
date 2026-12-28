#!/usr/bin/env bash
set -euo pipefail
dir=$(realpath "$1")
out=$2
segs=${3:-16}
total=$(cat frames.txt)
: > inputs.txt
for ((i=0; i<segs; i++)); do
  f="$dir/seg_$(printf %02d "$i").mp4"
  test -s "$f"
  expected=$((total*(i+1)/segs-total*i/segs))
  actual=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$f")
  [[ "$actual" == "$expected" ]] || { echo "Segment $i expected $expected frames, got $actual" >&2; exit 1; }
  [[ "$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate -of csv=p=0 "$f")" == "1920,1080,30/1" ]] || { echo "Segment $i format mismatch" >&2; exit 1; }
  echo "file '$f'" >> inputs.txt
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

exact_dur=$(python3 -c 'print("%.6f" % (int(open("frames.txt").read())/30))')

if [[ "${SPACE_SOUND:-false}" == true ]]; then
  test -s titan_sound.wav
  if [[ -n "$voice" ]]; then
    audio=(-i titan_sound.wav -i "$voice" -filter_complex "[1:a]volume=0.52[bed];[2:a:0][bed]amix=inputs=2:normalize=0:duration=longest,alimiter=limit=0.95:latency=1,apad,atrim=0:${exact_dur}[a]" -map 0:v -map '[a]')
  else
    audio=(-i titan_sound.wav -map 0:v -map 1:a:0 -af "apad,atrim=0:${exact_dur}")
  fi
elif [[ -n "$voice" ]]; then
  audio=(-i "$voice" -map 0:v -map 1:a:0 -af "apad,atrim=0:${exact_dur}")
else
  audio=(-map 0:v -an)
fi

ffmpeg -v error -y -f concat -safe 0 -i inputs.txt "${audio[@]}" -c:v copy -c:a aac -b:a 192k -movflags +faststart "$out"
