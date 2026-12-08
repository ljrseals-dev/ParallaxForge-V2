#pragma once
#include "parallaxforge/scene.hpp"
#include <cstdint>
#include <string>
#include <vector>
namespace pf {
struct Image{
 int width{},height{};std::vector<std::uint8_t> pixels;
 Image(int,int);void set(int,int,Color);Color get(int,int)const;
 bool write_ppm(const std::string&)const;
 bool write_png(const std::string&)const;
 bool write(const std::string&)const; // by extension
};
struct Camera{Vec2 position{};Vec3 position3d{};double vertical_fov{1.0471975512},zoom{1};};
class Renderer{
public:
 Image render(const Scene&,const Camera&,double time=0)const;
 static void render_demo_scene(Image&,const Scene&,const Camera&,double time); // 2D, seven planes
 static void render_3d_demo(Image&,const Scene&,const Camera&,double time);    // ray-marched 3D
};
}
