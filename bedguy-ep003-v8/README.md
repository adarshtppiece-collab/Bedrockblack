# BEDGUY EP003 V5 — C++ UV-Textured PBR Engine Rebuild (Why Almost Nobody Lives in the Middle of Australia)

Single continuous 634.801563-second documentary (19,045 frames @ 30 fps, 105 narration beats) on the proven C++ CPU rendering architecture (`film.cpp` + `director.inc` + `sound.py` + GitHub Actions 24-segment pipeline).

## V5 C++ Engine & Scene Upgrades
- **Full Perspective-Correct UV Texture Mapping & Smooth Normals (`.tmesh`):** Upgraded `film.cpp` from flat per-triangle RGB shading to real embedded RGB texture maps with bilinear filtering, smooth Phong vertex normal interpolation, per-material roughness/metallic specular, hemisphere + ground-bounce lighting, and directional soft ground shadows.
- **Per-Pixel Terrain Shading & Seamless 5-Ring LOD (`groundInf`):** Eliminated blocky checkerboard coastlines, stair-stepped salt crusts, and white T-junction cracks across Hadley Cell, Channel Country, Lake Eyre, Todd River, and Mound Springs.
- **Exact NASA Blue Marble Coastlines (`mapScene()`):** Replaced the coarse 35-point polygon with a 193-point Mainland Australia + 18-point Tasmania contour extracted directly from `data/earth.jpg`, with non-overlapping coastal city leader labels and properly placed Great Dividing Range label.
- **Grounded Scene Fixes:** Removed the riverbank swimming pool and flooded shoeboxes from Alice Springs; aligned Henley-on-Todd open-bottom boats along the dry channel; fixed Basin cutaway horizon seam; rebuilt Mound Spring as a smooth circular travertine crater; replaced red barns in 1890s Goldfields with textured Explorer's Tents and weathered frontier timber; removed magenta roof trim on coastal CBD towers and added varied skyline camera angles.
