# Handoff — WHITE HOLE EP002 Part 3 V2
Episode: Titan, the flooded canyons, methane seas and proposed ice-rich interior. Part 2 V5 locked. Part 3 uses the newly provided white_hole_v2p3f_timestamps.txt exactly, no narration rewrite. 
Native C++ CPU rasterizer from Part 2 V5. film.cpp is the renderer, assets.inc is the BIN loader, opening.inc/motion.inc/water.inc are shared geometry and environment routines, previous.inc retains Part 2 V5's final shot, director.inc is specific to P3, titles.inc is the restrained overlay layer. clock.py generates clock.inc, frames.txt, timeline.json. All assets checksummed.
join.bgra is exact final Part 2 V5 production frame 17923. At t=0–15.34 the existing world advances from the prior time, then transitions to canyon and the interior. Output 15824 frames at 30fps. Preview 6330 frames at 768×432, 12fps.
Dragonfly uses supplied printable components, simplified and reassembled manually. Artwork credit and license caveat in CREDITS.md. Scientific source file SOURCES.md. 
Next task: review complete preview and identify any shot-specific defects. Do not render production before approval. See README.md for installation, exact workflow name and audio assembly.

## V2 revision
p3_new.inc contains the spherical wedge and dense-ice scenes, planet-scale orbit visualization, Dragonfly flight and ground scenes, and seismic visualization. approved_probe.inc is the approved V6 exposed Huygens function. prepare_dragonfly.py is the author-time mesh conversion; the output BINs are supplied, so production needs no conversion. No script/timestamp modification. Original V1 and prior parts remain untouched.
