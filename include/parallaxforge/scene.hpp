#pragma once
#include "parallaxforge/math.hpp"
#include "parallaxforge/advanced.hpp"
#include <string>
#include <vector>
namespace pf {
struct Layer{
 std::string name;
 double depth{10},factor{1},factor_y{1};
 Vec2 tile_size{1024,512},drift{};
 Color tint{1,1,1,1};
 double haze_density{.3},haze_strength{1};
 bool pixel_snap{false};
 LayerMode mode{LayerMode::Flat};
 double blur_scale{0};
 int update_interval{1};
};
enum class Mood:int{Sunset=0,Dawn=1,Night=2,Winter=3,Storm=4};
const char* mood_name(Mood)noexcept;
struct Scene{
 Mood mood{Mood::Sunset};unsigned seed{7};bool castle{true},hero{true};
 std::string name{"Forest Ruins"};
 int width{480},height{270};
 double reference_depth{10},horizon{.5},horizon_falloff{.35};
 double vertical_fov{1.0471975512},log_curvature{1.05};
 bool use_log_scaling{false};
 Color sky{.85,.75,.65,1};
 std::vector<Layer> layers;
};
Scene forest_ruins_scene();
bool save_scene(const Scene&,const std::string&);
bool load_scene(Scene&,const std::string&,std::string&);
}
