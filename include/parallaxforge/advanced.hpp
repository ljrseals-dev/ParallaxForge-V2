#pragma once
#include "parallaxforge/math.hpp"
#include <cstdint>
#include <vector>
namespace pf {
enum class LayerMode:std::uint8_t{Flat=0,PerPixelDepth=1,Volumetric=2,ParallaxOcclusion=3};
struct DepthField{
 int width{},height{};std::vector<float> values;
 bool valid()const noexcept;
 double sample(double u,double v)const noexcept;
};
struct LayerRuntime{std::uint32_t update_interval{1},frame_counter{};bool should_update()noexcept;};
struct CameraSmoother{Vec2 value{};bool initialized{};Vec2 update(Vec2 target,double smoothing)noexcept;};
struct PomHit{double u{},v{},depth{};bool hit{};};
PomHit trace_pom(double u,double v,Vec2 ray_delta,int steps,const DepthField& height_map);
std::vector<double> normalized_volumetric_weights(int slices);
}
