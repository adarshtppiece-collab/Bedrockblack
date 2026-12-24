#!/usr/bin/env bash
set -euo pipefail
# ALLBLACK Local Codespaces Recovery Script (zero manual debugging)
# Usage: bash allblack/tools/recover_local.sh <RUN_ID> <part1|part2|part3|all> <V3> [production|preview] [20]
RUN_ID="${1:?Usage: recover_local.sh <RUN_ID> <part> <version> [quality] [segments]}"
PART="${2:?Missing part (part1|part2|part3|all)}"
VER="${3:-V3}"
QUAL="${4:-production}"
SEGS="${5:-20}"

mkdir -p allblack_out/segments allblack_out/final
echo "Downloading segment artifacts from run $RUN_ID..."
gh run download "$RUN_ID" --pattern "allblack-ep001-*-${VER}-seg-*" --dir allblack_out/segments || true
find allblack_out/segments -mindepth 2 -name "*.mp4" -exec mv -f {} allblack_out/segments/ \;

REPORT="$(python3 allblack/tools/check_segments.py --episode ep001 --part "$PART" --quality "$QUAL" --segments "$SEGS" --seg-dir allblack_out/segments)"
echo "Segment check: $REPORT"
MISSING_CNT="$(echo "$REPORT" | python3 -c "import sys,json; print(len(json.load(sys.stdin)['missing']))")"
if [ "$MISSING_CNT" -gt 0 ]; then
  echo "Re-rendering $MISSING_CNT missing/corrupted segments locally..."
  bash allblack/engine/build.sh
  echo "$REPORT" | python3 -c "import sys,json; [print(m['part'], m['job']) for m in json.load(sys.stdin)['missing']]" | while read -r PT JB; do
    python3 allblack/tools/render.py --action render --episode ep001 --part "$PT" --version "$VER" --quality "$QUAL" --segments "$SEGS" --job "$JB"
  done
fi

PARTS_LIST="$PART"
[ "$PART" = "all" ] && PARTS_LIST="part1 part2 part3"
[ "$PART" = "both" ] && PARTS_LIST="part1 part2"
for PT in $PARTS_LIST; do
  WAV="allblack_out/final/ALLBLACK_ep001_${PT}_${VER}_Soundscape.wav"
  if [ ! -f "$WAV" ]; then
    python3 allblack/tools/render_audio.py --episode ep001 --part "$PT" --version "$VER" --quality "$QUAL" --out "$WAV"
  fi
done

python3 allblack/tools/render.py --action merge --episode ep001 --part "$PART" --version "$VER" --quality "$QUAL" --segments "$SEGS" --audio-dir allblack_out/final
echo "RECOVERY COMPLETE -> allblack_out/final/"
ls -lh allblack_out/final/
