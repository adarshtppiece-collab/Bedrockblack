# WHITE HOLE EP002 • Titan • Part 1 V10
In a Codespaces terminal on main, upload the ZIP to the current directory and run

```bash
z="$(ls -t WHITEHOLE_EP002_Part1_V10*.zip | head -1)" && unzip -tq "$z" && unzip -p "$z" install-titan-p1-v10.sh | bash -s -- "$z"
```

The installer pulls main, checks the assets, regenerates the timeline, commits the V10 project and workflow, and pushes main. Previous versions stay intact. Run only on a trusted archive.

After reviewing the complete preview, open Actions → WHITE HOLE EP002 Titan Part 1 V10 → Run workflow. Select main, enable preview_approved and include_sound, leave skip_render off and source_run_id blank. Download the FINAL artifact. Only one video is exported. Mute its effects in KineMaster if desired. Align the original voice track at time zero.

16 parallel ranges, max 12 workers across jobs, 1920×1080 30 fps H.264 CRF 17 yuv420p. Assembly checks range lengths, order and format, then copies video and adds AAC effects. Failed assembly can reuse all 16 available artifacts within three days via skip_render and the original numeric source_run_id. Use the same revision. For missing segments rerun failed jobs first.

Local Linux rendering from this directory requires Bash, FFmpeg with libx264, Python 3, g++, Cairo and DejaVu Sans. Run bash setup.sh if needed, then bash build. For preview run WORKERS=4 CRF=22 bash render.sh 640 30 0 16598 video.mp4 then python3 sound.py and ffmpeg -i video.mp4 -i titan_sound.wav -c:v copy -c:a aac -b:a 192k -movflags +faststart preview.mp4.
