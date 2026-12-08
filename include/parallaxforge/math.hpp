#pragma once
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
namespace pf {
constexpr double kEpsilon=1e-9;
struct Vec2{double x{},y{};};
struct Vec3{double x{},y{},z{};};
struct Color{double r{},g{},b{},a{1};};
Vec2 operator+(Vec2,Vec2); Vec2 operator-(Vec2,Vec2); Vec2 operator*(Vec2,double);
double positive_mod(double value,double period);
double parallax_factor(double reference_depth,double depth);
double logarithmic_parallax_factor(double depth,double reference_depth,double strength);
double normalized_log_parallax(double linear_factor,double curvature);
double depth_from_factor(double reference_depth,double factor);
double depth_map_parallax(double far_factor,double near_factor,double depth_sample);
Vec2 layer_offset(Vec2 camera_px,Vec2 factor,Vec2 drift_px_sec={},double time_sec=0);
Vec2 wrap_offset(Vec2 offset,Vec2 tile_size);
double pixel_snap(double offset,double scale=1.0);
double smooth_camera(double current,double target,double smoothing);
double atmospheric_factor(double factor,double density);
double horizon_envelope(double screen_v,double horizon,double falloff);
Color srgb_to_linear(Color); Color linear_to_srgb(Color);
double focal_length_pixels(double viewport_height,double vertical_fov_radians);
Vec2 pinhole_project(Vec3 camera_relative,double focal_pixels);
double volumetric_slice_factor(int index,int count,double spread);
}
namespace pf {
// Content drawn at layer coordinate u appears at screen x = u + offset, so sampling is u = screen - offset.
double layer_sample_coord(double screen,double camera,double factor,double period);
double circle_of_confusion(double factor,double focus_factor,double aperture);
double motion_blur_length(double factor,double camera_velocity,double shutter,double max_blur);
double vignette(double u,double v,double strength,double radius);
Color beer_lambert(Color object,Color inscatter,double sigma,double distance); // linear light
}
