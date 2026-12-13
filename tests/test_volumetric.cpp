#include "parallaxforge/volumetric.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
namespace {
int n=0;void ck(bool b,const char*m){++n;if(!b)throw std::runtime_error(m);}
double sphere(pf::Vec3 p,pf::Vec3 c,double r){return std::sqrt((p.x-c.x)*(p.x-c.x)+(p.y-c.y)*(p.y-c.y)+(p.z-c.z)*(p.z-c.z))-r;}
double trunk(pf::Vec3 p,double x,double z){double a=std::hypot(p.x-x,p.z-z)-.18,b=std::abs(p.y-1.5)-1.5;return std::hypot(std::max(a,0.0),std::max(b,0.0))+std::min(std::max(a,b),0.0);}
}
int main(){try{using namespace pf;
 VolumetricSettings s;s.view_steps=72;s.shadow_steps=40;s.near_plane=.12;s.max_distance=18;s.extinction=.18;s.scattering=1.2;s.anisotropy=.3;
 VolumeLight l;l.position={0,1.5,-7};l.direction={0,0,1};l.intensity=90;l.radius=12;l.inner_cone_cos=.75;l.outer_cone_cos=.35;
 VolumeRay ray{{0,1.5,0},{0,0,-1}};
 // Flashlight through forest: deterministic heterogeneous medium and tree SDFs.
 VolumeScene forest;
 forest.signed_distance=[](Vec3 p){double d=1000;for(int z=0;z<5;++z){double zz=-2-z*2.2;d=std::min(d,trunk(p,-1.2,zz));d=std::min(d,trunk(p,1.2,zz));d=std::min(d,trunk(p,-2,zz-.8));d=std::min(d,trunk(p,2,zz-.8));}return d;};
 forest.density=[](Vec3 p){double canopy=std::clamp((p.y-1)/5,0.0,1.0);double noise=.55+.45*std::sin(p.x*2.7+p.z*1.3)*std::sin(p.y*3.1-p.z*.7);return std::max(0.0,(.18+.62*canopy)*noise);};
 auto forest_out=integrate_volumetric(ray,l,s,forest);
 ck(forest_out.view_samples>0&&forest_out.radiance.r>0&&std::isfinite(forest_out.radiance.r),"forest scattering absent");
 // Screen-space fallback and a foreground depth discontinuity.
 DepthField clear{32,16,std::vector<float>(512,.92f)};ScreenSpaceLight sl;sl.position={.92,.5};sl.depth=.92;sl.intensity=2;sl.radius=1;
 auto fallback=integrate_screen_space_fallback(clear,{.08,.5},.92,sl,s);
 ck(fallback.samples==s.view_steps&&fallback.radiance.r>0,"screen-space fallback failed");
 DepthField blocked=clear;for(int y=0;y<16;++y)for(int x=0;x<5;++x)blocked.values[std::size_t(y)*32+x]=.1f;
 auto blocked_out=integrate_screen_space_fallback(blocked,{.08,.5},.92,sl,s);
 ck(blocked_out.occluded&&blocked_out.radiance.r==0,"depth fallback ignored foreground occluder");
 // Fully occluded light: opaque SDF blocker lies between sample points and light.
 VolumeScene wall;wall.signed_distance=[](Vec3 p){return sphere(p,{0,1.5,-3.5},.75);};wall.density=[](Vec3){return 1.0;};
 auto dark=integrate_volumetric(ray,l,s,wall);
 ck(dark.radiance.r==0&&dark.radiance.g==0&&dark.radiance.b==0&&dark.shadow_samples>0,"fully occluded light leaked");
 // Camera near-plane crossing: begin at near distance, then stop at opaque plane.
 VolumeScene near_scene;near_scene.signed_distance=[](Vec3 p){return p.z+.08;};near_scene.density=[](Vec3){return 1.0;};
 auto near_out=integrate_volumetric(VolumeRay{{0,0,0},{0,0,-1}},l,s,near_scene);
 ck(near_out.view_samples==0&&near_out.occluded&&std::isfinite(near_out.transmittance),"near-plane intersection unstable");
 // Exercise the integrated 3D renderer entry point with its terrain SDF
 // and built-in world-space atmospheric density.
 Scene demo_scene=forest_ruins_scene();demo_scene.castle=false;
 Camera demo_camera;Image integrated(24,16);
 VolumeLight demo_light;demo_light.position={0,3,0};demo_light.direction={0,0,1};
 demo_light.intensity=80;demo_light.radius=40;demo_light.inner_cone_cos=.4;demo_light.outer_cone_cos=-.9;
 VolumetricSettings demo_settings=s;demo_settings.view_steps=12;demo_settings.shadow_steps=8;
 render_3d_volumetric_demo(integrated,demo_scene,demo_camera,0,demo_light,demo_settings);
 ck(integrated.pixels.size()==24u*16u*3u,"integrated 3D volumetric render returned invalid image");
 for(auto channel:integrated.pixels)ck(std::isfinite(double(channel)),"integrated 3D render emitted non-finite pixel");

 bool rejected=false;try{auto bad=s;bad.view_steps=1;(void)integrate_volumetric(ray,l,bad,forest);}catch(const std::invalid_argument&){rejected=true;}
 ck(rejected,"invalid sample count accepted");
 std::cout<<"PASS "<<n<<" volumetric assertions\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
