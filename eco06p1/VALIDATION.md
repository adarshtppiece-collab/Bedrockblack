# EP006 Part 1 V6 Validation
- Original words.txt verified byte-for-byte identical to econova_v6_p1_timestamps.txt; clock.py | cmp - cues.json passed (204 captions).
- raster.cpp compiled cleanly; py_compile passed on all Python scripts.
- All 63 shots (189 start/middle/end frames) audited against all 7 physical-realism & zero-clipping rules: 0 violations.
- check.py determinism verified across all 12 segment boundaries at 10 fps and 30 fps.
- sha256sum -c manifest and sha256sum -c RELEASE passed.
- Full-length 864x486 @ 10fps preview MP4 (4,500 frames) rendered and stitched from exact V6 source.
