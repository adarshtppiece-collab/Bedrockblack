# EP006 Part 2 V2 Validation
- Original words.txt verified byte-for-byte identical to econova_v6_p2_timestamps.txt; clock.py | cmp - cues.json passed (190 captions).
- Part 1 V6 -> Part 2 V2 Frame 0 handoff pixel-diff check @ 1920x1080: max_diff = 0, mean_diff = 0.000000.
- AUTO SERVICE 3D sign verified 100% inside 16:9 safe area; raster.cpp compiled cleanly; py_compile passed on all Python scripts.
- All 30 shots (90 start/middle/end frames) verified cleanly; check.py determinism verified across all 12 segment boundaries at 10 fps and 30 fps.
- sha256sum -c manifest and sha256sum -c RELEASE passed.
