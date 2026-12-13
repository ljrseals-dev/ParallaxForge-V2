# Volumetric lighting

Author: Lewis James Seals Jr. (@ljrseals-dev)  
License: MIT, consistent with the repository license.

## Rendering paths

The optional module in `include/parallaxforge/volumetric.hpp` exposes two
explicit paths:

- **World-space volume integration** (`integrate_volumetric`): marches camera
  rays through a participating medium, samples a world-space density callback,
  evaluates a Henyey-Greenstein phase function, applies spotlight cone and
  inverse-square attenuation, and sphere-traces the scene SDF toward the light
  for per-sample visibility.
- **Depth-buffer fallback** (`integrate_screen_space_fallback`): performs
  screen-space radial integration and terminates at foreground depth
  discontinuities. It is an approximation, not a substitute for the
  world-space path.

Both paths use bounded configurable sample counts, normalized depth conventions,
and explicit validation. The camera ray starts at `near_plane`; geometry
intersecting that plane terminates the march before medium sampling. The image
helpers convert sRGB to linear light before adding the scattering overlay.

## Minimal integration

```cpp
#include "parallaxforge/volumetric.hpp"

pf::VolumeScene volume;
volume.signed_distance = [](pf::Vec3 p) {
    // Return positive distance in free space and <= 0 inside opaque geometry.
    return scene_sdf(p);
};
volume.density = [](pf::Vec3 p) {
    // Return non-negative world-space participating-medium density.
    return fog_density(p);
};

pf::VolumeLight flashlight;
flashlight.position = {0.0, 1.5, -7.0};
flashlight.direction = {0.0, 0.0, 1.0};
flashlight.intensity = 90.0;
flashlight.radius = 12.0;

pf::VolumetricSettings settings;
settings.view_steps = 72;
settings.shadow_steps = 40;

pf::apply_volumetric_lighting(
    image,
    [&](int x, int y) { return make_camera_ray(x, y); },
    flashlight, settings, volume);
```

If a renderer cannot expose a world-space SDF, provide a normalized
near=0/far=1 `DepthField` and call `apply_screen_space_fallback`.

## Verification scenes

`tests/test_volumetric.cpp` exercises four required cases:

1. Flashlight through a deterministic procedural forest medium with trunk SDFs.
2. Screen-space fallback with clear depth and a foreground depth blocker.
3. Fully occluded spotlight with an opaque SDF blocker.
4. Geometry crossing the camera near plane.

The tests assert scattering, occlusion, sample execution, finite transmittance,
and invalid sample-count rejection. These are functional regression tests,
not approved pixel goldens.

## Golden-reference policy

No golden images are checked in by this change. A golden image must be rendered
from an independently approved reference implementation, with fixed camera,
resolution, scene seed, light parameters, and documented max/mean pixel-error
limits. Candidate outputs must not be promoted automatically. The golden
comparison gate remains blocked until those references and thresholds are
reviewed and committed.
