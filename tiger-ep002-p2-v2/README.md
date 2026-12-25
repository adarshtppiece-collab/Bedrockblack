# Mammalia • EP002 Tiger • Part 2 V2

Upload `TigerP2V2.zip` at repository root on `main`. In Codespaces run:

    git pull --ff-only && unzip -p TigerP2V2.zip install-tiger-p2-v2.sh | bash -s -- TigerP2V2.zip

Select **Mammalia EP002 Tiger Part 2 V2** in Actions. Choose **Motion review** or **Full 1080p**.

### V2 Upgrades
- **Full CC0 3D Asset Port:** Replaces the procedural tiger, both deer, fallen log, grass clumps, and background trees with the exact Part 1 V5 CC0 models (`tiger.bin`, `animated_deer.bin`, `wood.bin`, `blade.bin`, `tree.bin`) and alpha-tested foliage + contact AO.
- **Smooth V5 Animations:** Catmull-Rom cubic walk interpolation + loop-seam blend, natural feline stalk crouch (never squashed), subtle breathing/sway on still shots, dynamic bounding sprint & extending claws (`228–263s`, `280–301s`), deer chewing/bounding retreat, and observer deer hoof-stamping (`402–405s`).
- **Clean Labels Only:** Removed obvious `"Paw pads / illustration"` text and added smooth fades to the remaining scientific/temporal context cues (`Scent transport`, `Stride study`, `Replay`, `Southern India`).
- **Exact Part 2 Timestamp Sync:** Keeps all `14,790` frames (`493.00s` @ 30fps) locked to `mammalia_v2_part2_timestamps.txt`.
- **Hardened GitHub Actions:** Fast headless `setup.sh`, `20m` render timeout, `retention-days: 1`, and automatic post-assemble cleanup of all 24 intermediate segment artifacts.

Copy `CREDITS.md` into your video description.
