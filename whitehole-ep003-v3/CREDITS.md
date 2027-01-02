# WHITE HOLE EP003 V2 — assets and credits
- Earth: NASA Blue Marble-derived day raster via thematicmapping webgl-earth https://github.com/turban/webgl-earth/blob/master/images/2_no_clouds_4k.jpg . Night raster from three-globe https://github.com/vasturiano/three-globe/blob/master/example/img/earth-night.jpg ; exact underlying product not verified. No modern lights on ancient Earth shots.
- Solar System Scope, Solar Textures, CC BY 4.0: https://www.solarsystemscope.com/textures/ ; https://creativecommons.org/licenses/by/4.0/ . Source: downloaded Moon (8192x4096), Earth clouds (8192x4096), Jupiter (4096x2048 as returned), Neptune and Sun (2048x1024) and Stars+Milky Way (2048x1024). Downloaded from https://www.solarsystemscope.com/textures/download/ . Converted to RGB texture caches, high-res maps downsampled to 4096x2048 for the renderer, lighting modified in rendering. Solar System Scope notes some gaps are reconstructed and colors tuned; not raw photometry.
- Voyager.glb and Voyager Probe (B).glb: NASA 3D Resources, user-provided official models. Converted mesh retained; https://science.nasa.gov/resource/voyager-3d-model/ and https://science.nasa.gov/3d-resources/voyager-probe-b/ .
- Saturn map/ring profile: prior EP002 NASA/JPL-Caltech/Cassini ISS inputs.
- Andromeda data: user-provided NASA/Hubble material. Ground-based M31 image: T. Rector and B. Wolpa (NOAO/AURA/NSF), https://science.nasa.gov/asset/hubble/ground-based-image-of-andromeda-galaxy-m31/ . Hubble mosaic supplied but not shown as a framed image: https://science.nasa.gov/asset/hubble/andromeda-galaxy-m31-mosaic/ . Spatial galaxy uses deprojected masked photometry and a modeled stellar volume. Exact 3D geometry is illustrative; no claim of measured galaxy depth.
- Original renderer models, illustrative lunar array, mirror, ice nucleus, distance-scale stage, and speculative interstellar craft.
- Original user-supplied ElevenLabs narration, unchanged bytes; no added music or sound effects.

- **ESA Rosetta comet (67P)**: Steren (Sketchfab, CC-BY-SA-4.0) — decimated to `comet.bin`
- **Parker Solar Probe (Sun's Kisser)**: Little Cammie (Sketchfab, CC-BY-4.0) — baked to `probe.bin`

### V7 Scientific & Illustrative Disclaimers
- **ESA Rosetta comet (67P / `comet.bin`)**: Used as a representative comet nucleus shape for visual clarity, not claiming 67P is a confirmed Oort Cloud comet.
- **Parker Solar Probe (`probe.bin`)**: Used strictly as an illustrative visual stand-in for the hypothetical 0.1c interstellar probe; the real Parker Solar Probe cannot travel at 10% of the speed of light.
- **Oort Cloud & Late Cretaceous Earth**: Explicitly illustrative scientific visualizations (sparse 3D spherical Oort Cloud distribution per NASA reference; procedural Late Cretaceous Maastrichtian paleogeography with Western Interior Seaway, wide Tethys Sea, island-continent India, and ice-free poles).
