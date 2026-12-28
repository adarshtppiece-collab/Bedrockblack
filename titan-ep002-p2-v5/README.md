# WHITE HOLE • EP002 Titan • Part 2 V5

Install from the repository root in a clean Codespace with an upstream branch. The installer pulls fast-forward only, verifies the archive and assets, commits this isolated directory and workflow and pushes to your configured remote. V4 and Part 1 stay intact.

```bash
z="$(ls -t WHITEHOLE_EP002_Part2_V5*.zip | head -n1)" && unzip -tq "$z" && unzip -p "$z" install-titan-p2-v5.sh | bash -s -- "$z"
```

After preview approval, select **WHITE HOLE EP002 Titan Part 2 V5** in Actions. Leave skip_render off and source_run_id blank. For assembly recovery, use skip_render with a previous V5 run ID while all 16 segments are available. Successful standard assembly removes intermediate artifacts after final upload. Download the final artifact within 14 days. The sounded MP4 has synthesized ambience and effects only. Use video_only.mp4 in KineMaster for a clean track. Place the revised voice at 00:00.000, no speed change.

From titan-ep002-p2-v5 on Linux with g++, Python 3, Cairo, DejaVu Sans and FFmpeg, run bash setup.sh then bash build. Preview with WORKERS=4 bash render.sh 640 10 0 5975 preview.mp4. The range is half open. Full HD is 17924 frames at 30 fps. No runtime download of art is required. Precompiled meshes and PBR maps are inherited, including reduced-resolution textures. Credits are inherited and not a fresh commercial license audit.

## Voice corrections before release
00:13.480–00:17.120. Replace the combined Great Lakes claim with “That's larger than either Lake Superior or Lake Huron.” Preserve the following cue at 00:17.120. NASA gives approximately 125,000 square km and the EPA lists 31,700 and 23,000 square miles respectively.
https://science.nasa.gov/missions/cassini/titan-flyby-t-91-looking-for-waves/
https://www.epa.gov/greatlakes/physical-features-great-lakes

Check pronunciations of Ligeia Mare, Seldon Fretum and Moray Sinus against the actual recording. Whisper fragments do not establish mispronunciations. Review all scientific claims before publishing. No revised audio was packaged.
