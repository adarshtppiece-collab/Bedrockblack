# ECONOVA EP005 Part 1 V6

5:34 duration. Watch the full 768×432 10 fps preview before pressing Run workflow. This is the same absolute-time director and C++ renderer as the full-quality 1920×1080 30 fps output.

Install from the repository root on main. Upload the ZIP to main and run the one-paste bootstrap (provided in chat and BOOTSTRAP.txt). It synchronizes main, handles the Android numbered ZIP suffix, tests and installs it, then commits and pushes. V1's tracked managed workflow is removed if present. No automatic production trigger.

After approval run ECONOVA EP005 Part 1 V6 from Actions, check approved, leave recovery blank. The run uses 12 independently encoded segments (835 frames per production segment). Actions uploads one final MP4, with Foley and no voice track. Add narration at t=0 in KineMaster. Interim segments are retained until assembly has been validated and final artifact upload is successful. If merge fails, use the earlier run ID as recovery, with identical source checksum. Failed render jobs may be rerun before cleanup.

Dependencies: Ubuntu 24.04, C++17 compiler, Python3 + NumPy and Cairo, DejaVu Sans, FFmpeg. setup.sh compiles raster.cpp. No online model retrieval or Blender installation required at render time.

Local full preview:
    bash setup.sh
    for i in {0..11}; do bash segment.sh "$i" preview; done
    bash assemble.sh preview

Attributions in ASSET_CREDITS.md. Final audio target AAC 256 kbps. No narration. Source timestamps unchanged. Never mix V1 and V2 segments.
