# WHITE HOLE EP002 — Titan Part 3 V2
This isolated project extends Part 2 V5 and does not alter Part 1 or Part 2. First production frame uses the exact raw Part 2 V5 final frame. No narration audio supplied. The final video and preview are silent.

## Render
Compile: `bash setup.sh && bash build`
Preview command: `WORKERS=8 bash render.sh 768 12 0 6330 preview.mp4` (adjust WORKERS to available cores).
Final: 1920x1080, 30 fps, 15824 frames, H.264 CRF16, yuv420p.
The timestamp file ends at 527.460 s. Quantization to whole frames produces 527.466667 s at 30 FPS.
Use workflow **WHITE HOLE EP002 Titan Part 3 V2** after preview approval. 16 segments, max 12 concurrent. Recovery: skip_render=true and source_run_id of a complete segment run. Intermediate segments are deleted only following successful normal final upload.
Install ZIP from repository root using:
```bash
f=$(ls -t WHITEHOLE_EP002_Part3_V2*.zip | head -n1) && unzip -p "$f" install-titan-p3-v2.sh | bash -s -- "$f"
```
No old project is removed. User must authorize push by running command in authenticated Codespace.
## Timing and audio
Use the supplied word-level timestamps in timestamps.txt. timeline.json is a readable direction index. In KineMaster place narration at Part 3 frame 0, append after Part 2; do not time stretch this video. Preview is identical engine/direction at lower resolution/frame rate, silent. 
## Scientific limitations
Interior, wet ice, temperatures and seismic structures are competing model illustrations, not measured geography. Flight scene is illustrative and not an exact engineering flight simulation. See SOURCES.md and CREDITS.md.
