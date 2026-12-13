#include "parallaxforge/volumetric.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace pf { namespace {
Vec3 add(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
Vec3 mul(Vec3 a,double s){return {a.x*s,a.y*s,a.z*s};}
double dot3(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
double len(Vec3 a){return std::sqrt(dot3(a,a));}
Vec3 unit(Vec3 a){double n=len(a);return n>1e-12&&std::isfinite(n)?mul(a,1/n):Vec3{};}
double sat(double x){return std::clamp(x,0.0,1.0);}
void validate(const VolumetricSettings&s){
 if(s.view_steps<2||s.view_steps>512||s.shadow_steps<1||s.shadow_steps>256||
    !(s.near_plane>=0)||!(s.max_distance>s.near_plane)||!(s.extinction>=0)||
    !(s.scattering>=0)||!(s.shadow_bias>0)||!(s.density_scale>=0)||
    !std::isfinite(s.max_distance)||!std::isfinite(s.near_plane)||
    !std::isfinite(s.extinction)||!std::isfinite(s.scattering))
  throw std::invalid_argument("invalid volumetric settings");
}
double phase(double c,double g){g=std::clamp(g,-.9,.9);double d=std::pow(std::max(1e-8,1+g*g-2*g*c),1.5);return (1-g*g)/(12.566370614359172*d);}
double cone_weight(Vec3 from_light,const VolumeLight&l){
 Vec3 axis=unit(l.direction);if(len(axis)<1e-12)return 1;
 double c=dot3(unit(from_light),axis);if(c<=l.outer_cone_cos)return 0;
 if(l.inner_cone_cos<=l.outer_cone_cos)return 1;
 double t=sat((c-l.outer_cone_cos)/(l.inner_cone_cos-l.outer_cone_cos));return t*t*(3-2*t);
}
bool shadowed(Vec3 p,Vec3 to_light,double distance,const VolumetricSettings&s,const VolumeScene&scene,int&count){
 if(distance<=s.shadow_bias)return false;
 Vec3 d=unit(to_light);double t=s.shadow_bias;
 for(int i=0;i<s.shadow_steps&&t<distance-s.shadow_bias;++i){
  double sd=scene.signed_distance(add(p,mul(d,t)));++count;
  if(!std::isfinite(sd)||sd<=s.shadow_bias)return true;
  t+=std::max(s.shadow_bias,std::min(sd*.8,distance-t));
 }
 return false;
}
Color overlay(const DepthField&depth,Vec2 pixel,double pixel_depth,const ScreenSpaceLight&light,const VolumetricSettings&s,int&count,bool&blocked){
 Color out{0,0,0,1};double dx=light.position.x-pixel.x,dy=light.position.y-pixel.y;
 double distance=std::hypot(dx,dy);if(distance<=1e-9||distance>light.radius)return out;
 double ds=1.0/s.view_steps,trans=1,falloff=std::max(0.0,1-distance/light.radius);
 for(int i=0;i<s.view_steps;++i){
  double t=(i+.5)*ds,u=pixel.x+dx*t,v=pixel.y+dy*t;
  double ray_depth=pixel_depth+(light.depth-pixel_depth)*t;
  ++count;
  if(depth.sample(u,v)+s.depth_bias<ray_depth){blocked=true;break;}
  double density=(1-t)*falloff,atten=std::exp(-s.extinction*density*ds*32);
  double a=trans*density*s.scattering*ds*light.intensity*.35;
  out.r+=light.color.r*a;out.g+=light.color.g*a;out.b+=light.color.b*a;trans*=atten;
 }
 return out;
}
Color add(Color a,Color b){return {a.r+b.r,a.g+b.g,a.b+b.b,1};}
} // namespace
VolumetricResult integrate_volumetric(const VolumeRay&r,const VolumeLight&l,const VolumetricSettings&s,const VolumeScene&scene){
 validate(s);if(!scene.signed_distance||!scene.density)throw std::invalid_argument("world-space volumetrics require SDF and density callbacks");
 Vec3 dir=unit(r.direction);if(len(dir)<1e-12)throw std::invalid_argument("volume ray direction is zero");
 VolumetricResult out;double end=std::min(s.max_distance,s.near_plane+(l.radius>0?l.radius:s.max_distance));
 if(end<=s.near_plane)return out;double step=(end-s.near_plane)/s.view_steps;
 for(int i=0;i<s.view_steps;++i){
  double t=s.near_plane+(i+.5)*step;Vec3 p=add(r.origin,mul(dir,t));
  double sd=scene.signed_distance(p);if(!std::isfinite(sd)||sd<=0){out.occluded=true;break;}
  ++out.view_samples;Vec3 to_light=sub(l.position,p);double ld=len(to_light);
  if(ld<=1e-9||ld>=l.radius)continue;
  double cone=cone_weight(mul(to_light,-1),l);if(cone<=0)continue;
  if(shadowed(p,to_light,ld,s,scene,out.shadow_samples))continue;
  double density=scene.density(p);if(!std::isfinite(density)||density<=0)continue;density*=s.density_scale;
  double attenuation=1/(1+ld*ld),ph=phase(dot3(mul(dir,-1),unit(to_light)),s.anisotropy);
  double trans=std::exp(-s.extinction*density*step);
  double amount=out.transmittance*s.scattering*density*step*l.intensity*attenuation*cone*ph;
  out.radiance.r+=l.color.r*amount;out.radiance.g+=l.color.g*amount;out.radiance.b+=l.color.b*amount;
  out.transmittance*=trans;
 }
 out.radiance.a=1;return out;
}
ScreenSpaceResult integrate_screen_space_fallback(const DepthField&d,Vec2 p,double z,const ScreenSpaceLight&l,const VolumetricSettings&s){
 validate(s);if(!d.valid())throw std::invalid_argument("screen-space fallback requires a valid depth field");
 ScreenSpaceResult r;r.radiance=overlay(d,p,sat(z),l,s,r.samples,r.occluded);return r;
}
void apply_volumetric_lighting(Image&im,const std::function<VolumeRay(int,int)>&ray,const VolumeLight&l,const VolumetricSettings&s,const VolumeScene&scene){
 if(!ray)throw std::invalid_argument("ray generator is empty");
 for(int y=0;y<im.height;++y)for(int x=0;x<im.width;++x){
  auto v=integrate_volumetric(ray(x,y),l,s,scene);Color base=srgb_to_linear(im.get(x,y));im.set(x,y,linear_to_srgb(add(base,v.radiance)));
 }
}
void apply_screen_space_fallback(Image&im,const DepthField&d,const ScreenSpaceLight&l,const VolumetricSettings&s){
 if(!d.valid())throw std::invalid_argument("screen-space fallback requires a valid depth field");
 for(int y=0;y<im.height;++y)for(int x=0;x<im.width;++x){
  double u=(x+.5)/im.width,v=(y+.5)/im.height,z=d.sample(u,v);
  auto r=integrate_screen_space_fallback(d,{u,v},z,l,s);Color base=srgb_to_linear(im.get(x,y));im.set(x,y,linear_to_srgb(add(base,r.radiance)));
 }
}
} // namespace pf
