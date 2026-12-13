#pragma once
#include "parallaxforge/advanced.hpp"
#include "parallaxforge/renderer.hpp"
#include <functional>
namespace pf {
struct VolumeRay { Vec3 origin{}; Vec3 direction{0,0,-1}; };
struct VolumeLight {
 Vec3 position{}; Vec3 direction{0,0,1}; Color color{1,1,1,1};
 double intensity{8}, radius{24}, inner_cone_cos{0.92}, outer_cone_cos{0.78};
};
struct VolumetricSettings {
 int view_steps{64}, shadow_steps{32};
 double near_plane{0.1}, max_distance{80}, extinction{0.12}, scattering{0.9};
 double anisotropy{0.25}, shadow_bias{0.025}, density_scale{1}, depth_bias{0.01};
};
struct VolumeScene {
 std::function<double(Vec3)> signed_distance; // positive outside opaque geometry
 std::function<double(Vec3)> density; // non-negative world-space medium density
};
struct VolumetricResult {
 Color radiance{}; double transmittance{1}; int view_samples{}, shadow_samples{}; bool occluded{};
};
struct ScreenSpaceLight {
 Vec2 position{}; double depth{1}; Color color{1,1,1,1};
 double intensity{1}, radius{0.35};
};
struct ScreenSpaceResult { Color radiance{}; int samples{}; bool occluded{}; };
VolumetricResult integrate_volumetric(const VolumeRay&,const VolumeLight&,const VolumetricSettings&,const VolumeScene&);
ScreenSpaceResult integrate_screen_space_fallback(const DepthField&,Vec2 pixel,double pixel_depth,const ScreenSpaceLight&,const VolumetricSettings&);
void apply_volumetric_lighting(Image&,const std::function<VolumeRay(int,int)>&,const VolumeLight&,const VolumetricSettings&,const VolumeScene&);
void apply_screen_space_fallback(Image&,const DepthField&,const ScreenSpaceLight&,const VolumetricSettings&);

// Integrated 3D demo path using the backend terrain/ruins SDF and world-space fog.
void render_3d_volumetric_demo(Image&,const Scene&,const Camera&,double time,
                               const VolumeLight&,const VolumetricSettings&);
} // namespace pf
