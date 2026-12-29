#!/usr/bin/env bash
set -euo pipefail
dir=$(realpath "$1")
out=$2
segs=${3:-24}
total=$(cat frames.txt)
: > inputs.txt
for ((i=0; i<segs; i++)); do
  f="$dir/seg_$(printf %02d "$i").mp4"
  test -s "$f"
  expected=$(( (i + 1) * total / segs - i * total / segs ))
  actual=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$f")
  [[ "$actual" == "$expected" ]] || { echo "Segment $i expected $expected, got $actual" >&2; exit 1; }
  [[ "$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height,r_frame_rate -of csv=p=0 "$f")" == "1920,1080,30/1" ]] || { echo "Format mismatch seg $i" >&2; exit 1; }
  echo "file '$f'" >> inputs.txt
done
exact_dur=$(python3 -c 'print("%.6f" % (int(open("frames.txt").read()) / 30.0))')
test -s river_sound_p2.wav
# Export ONLY ONE final SFX-only MP4 (no narration, no silent duplicate, -c:v copy)
ffmpeg -v error -y -f concat -safe 0 -i inputs.txt -i river_sound_p2.wav \
  -map 0:v:0 -map 1:a:0 -c:v copy -c:a aac -b:a 192k \
  -af "apad,atrim=0:${exact_dur}" -movflags +faststart "$out"
python3 - "$out" <<'PY'
import sys, subprocess, json
v = json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0','-show_streams','-of','json',sys.argv[1]]))['streams'][0]
n = int(open('frames.txt').read())
assert (v['codec_name'], v['width'], v['height'], v['pix_fmt'], v['avg_frame_rate'], int(v['nb_frames'])) == ('h264', 1920, 1080, 'yuv420p', '30/1', n)
assert abs(float(v['duration']) - n / 30.0) < 0.002
print(f"VERIFIED PART 2 V2 MASTER: {n} frames ({n/30.0:.3f}s) 1920x1080@30 + AAC 192k SFX")
PY
ffmpeg -v error -i "$out" -f null -
rm -f inputs.txt river_sound_p2.wav video_only.mp4
