# V6 verification
- Local C++ compilation and independent rendering of all 12 preview segments completed.
- Full preview 334.000 seconds, 768x432, 10 fps, 3340 decoded frames, H.264 yuv420p, stereo AAC 48 kHz at measured 242266 bps. Presentation timestamps checked for zero missing or duplicate frame times.
- All segment SHA-256 checks passed. Determinism test repeated frames on each side of the 11 segment boundaries at both 10 and 30 fps.
- Three-frame production resolution smoke test: 1920x1080, H.264, 30 fps.
- Source assets included as converted triangle meshes with checksums; no external download at render time.
- Local archive and installation checks are performed before delivery. The GitHub Actions workflow is preflighted locally, not executed on GitHub.
- Visual checks sampled key shots including opening, historical record, moving day, highway, construction and replacement-cost ending. Full preview is provided for user approval, not a guarantee that every individual frame or semantic action is flawless.
- Known limitations: stylized procedural block characters, some simplified environments and gestures, construction represented by progressive staged geometry rather than a fully articulated construction crew. Original models were converted to CPU-friendly triangle meshes. Effects are synthesized Foley; no narration or music. Reduced frame rate in preview is not the production motion quality.
