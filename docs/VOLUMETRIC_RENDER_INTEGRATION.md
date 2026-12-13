# Integrated volumetric rendering

Author: Lewis James Seals Jr. (@ljrseals-dev)  
MIT license; see the repository LICENSE.

The public API in `include/parallaxforge/volumetric.hpp` offers:

- `integrate_volumetric`: world-space view-ray integration over a density field,
  spotlight cone, inverse-square attenuation, Henyey-Greenstein phase, Beer-Lambert
  transmittance, and SDF shadow marching.
- `integrate_screen_space_fallback`: depth-buffer radial scattering for renderers
  that cannot expose a world-space signed-distance field.
- `render_3d_volumetric_demo`: integrated ParallaxForge 3D path. It first renders
  the existing 3D scene, then uses the same terrain/ruins SDF plus deterministic
  atmospheric density to composite the volumetric overlay in linear light.

The ray marcher begins at the configured camera near plane and stops when the
opaque scene SDF is reached. Sample counts are bounded and configurable. The
screen-space fallback is an approximation, not a physically equivalent replacement
for the world-space path.

## Candidate scene renders

Build target `pf-volumetric-reference-scenes` writes four deterministic P6 PPM
candidate scenes: flashlight-through-forest, screen-space-fallback,
fully-occluded-light, and light-intersects-camera-near-plane. CTest runs this
generator. Candidate renders are implementation outputs, not independent
reference goldens; they must not be promoted automatically.

## Golden policy

No approved golden images or pixel tolerances are fabricated by this change.
A separate reference renderer must supply each golden image, plus explicit
per-scene maximum and mean channel-error thresholds. The video-maker verification
harness compares only those approved references and remains BLOCKED while any
reference or threshold is missing.
