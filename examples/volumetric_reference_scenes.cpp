#include "parallaxforge/volumetric.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
double sphere(pf::Vec3 p,pf::Vec3 c,double r){
 return std::sqrt((p.x-c.x)*(p.x-c.x)+(p.y-c.y)*(p.y-c.y)+(p.z-c.z)*(p.z-c.z))-r;
}
double trunk(pf::Vec3 p,double x,double z){
 double a=std::hypot(p.x-x,p.z-z)-.18,b=std::abs(p.y-1.5)-1.5;
 return std::hypot(std::max(a,0.0),std::max(b,0.0))+std::min(std::max(a,b),0.0);
}
pf::VolumeRay camera_ray(int x,int y,int w,int h){
 double dx=((x+.5)/w-.5)*.62,dy=(.5-(y+.5)/h)*.36;
 double n=std::sqrt(dx*dx+dy*dy+1);
 return {{0,1.5,0},{dx/n,dy/n,-1/n}};
}
pf::Image background(int w,int h){
 pf::Image image(w,h);
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  double v=double(y)/h;
  image.set(x,y,{.035+.12*v,.055+.16*v,.10+.22*v,1});
 }
 return image;
}
void forest_silhouette(pf::Image& image){
 for(int y=0;y<image.height;++y)for(int x=0;x<image.width;++x){
  double u=(double(x)/image.width-.5)*12;
  for(double tx:{-2.0,-1.2,1.2,2.0}){
   double width=.07+.03*(1.0-double(y)/image.height);
   if(std::abs(u-tx)<width && y>image.height/5){
    image.set(x,y,{.012,.025,.025,1});
   }
  }
 }
}
pf::VolumeScene forest_scene(bool blocker){
 pf::VolumeScene scene;
 scene.signed_distance=[blocker](pf::Vec3 p){
  double d=1000;
  for(int z=0;z<6;++z){
   double zz=-2.0-z*2.2;
   d=std::min(d,trunk(p,-1.2,zz));d=std::min(d,trunk(p,1.2,zz));
   d=std::min(d,trunk(p,-2.0,zz-.8));d=std::min(d,trunk(p,2.0,zz-.8));
  }
  if(blocker)d=std::min(d,sphere(p,{0,1.5,-3.5},.72));
  return d;
 };
 scene.density=[](pf::Vec3 p){
  double canopy=std::clamp((p.y-1.0)/5.0,0.0,1.0);
  double variation=.55+.45*std::sin(p.x*2.7+p.z*1.3)*std::sin(p.y*3.1-p.z*.7);
  return std::max(0.0,(.18+.62*canopy)*variation);
 };
 return scene;
}
pf::VolumeLight flashlight(){
 pf::VolumeLight light;light.position={0,1.5,-7};light.direction={0,0,1};
 light.intensity=90;light.radius=12;light.inner_cone_cos=.75;light.outer_cone_cos=.35;
 light.color={1.0,.82,.58,1};return light;
}
pf::VolumetricSettings settings(){
 pf::VolumetricSettings s;s.view_steps=72;s.shadow_steps=40;s.near_plane=.12;
 s.max_distance=18;s.extinction=.18;s.scattering=1.2;s.anisotropy=.3;return s;
}
bool render_world(const std::filesystem::path& path,bool blocker){
 auto image=background(160,90);forest_silhouette(image);
 auto scene=forest_scene(blocker);auto light=flashlight();auto cfg=settings();
 pf::apply_volumetric_lighting(image,[](int x,int y){return camera_ray(x,y,160,90);},
                               light,cfg,scene);
 return image.write_ppm(path.string());
}
bool render_fallback(const std::filesystem::path& path){
 auto image=background(160,90);pf::DepthField depth{160,90,std::vector<float>(160*90,.92f)};
 for(int y=0;y<90;++y)for(int x=68;x<78;++x){
  depth.values[std::size_t(y)*160+x]=.18f;
  image.set(x,y,{.012,.018,.025,1});
 }
 pf::ScreenSpaceLight light;light.position={.91,.48};light.depth=.92;
 light.intensity=2.4;light.radius=1.0;light.color={.7,.82,1,1};
 auto cfg=settings();pf::apply_screen_space_fallback(image,depth,light,cfg);
 return image.write_ppm(path.string());
}
bool render_near_plane(const std::filesystem::path& path){
 auto image=background(160,90);auto scene=forest_scene(false);
 const auto forest_sdf=scene.signed_distance;
 scene.signed_distance=[forest_sdf](pf::Vec3 p){return std::min(p.z+.08,forest_sdf(p));};
 auto light=flashlight();auto cfg=settings();cfg.near_plane=.1;
 pf::apply_volumetric_lighting(image,[](int x,int y){return camera_ray(x,y,160,90);},
                               light,cfg,scene);
 return image.write_ppm(path.string());
}
}
int main(int argc,char**argv){
 if(argc!=2){std::cerr<<"usage: pf-volumetric-reference-scenes OUTPUT_DIR\n";return 64;}
 try{
  std::filesystem::path out(argv[1]);std::filesystem::create_directories(out);
  const bool ok=
   render_world(out/"flashlight-through-forest.ppm",false)&&
   render_fallback(out/"screen-space-fallback.ppm")&&
   render_world(out/"fully-occluded-light.ppm",true)&&
   render_near_plane(out/"light-intersects-camera-near-plane.ppm");
  if(!ok){std::cerr<<"failed to write one or more candidate scenes\n";return 1;}
  std::cout<<"Wrote four deterministic candidate volumetric scenes to "<<out<<"\n";
  return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
