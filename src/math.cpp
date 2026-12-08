#include "parallaxforge/math.hpp"
namespace pf {
Vec2 operator+(Vec2 a,Vec2 b){return {a.x+b.x,a.y+b.y};}
Vec2 operator-(Vec2 a,Vec2 b){return {a.x-b.x,a.y-b.y};}
Vec2 operator*(Vec2 a,double s){return {a.x*s,a.y*s};}
double positive_mod(double x,double p){if(!(p>0)||!std::isfinite(p))throw std::invalid_argument("period must be finite and positive");return x-p*std::floor(x/p);}
double parallax_factor(double ref,double d){if(!(ref>0)||!(d>0))throw std::invalid_argument("depth must be positive");return std::clamp(ref/d,0.0,2.0);}
double logarithmic_parallax_factor(double d,double ref,double k){if(!(d>0)||!(ref>0)||!(k>0)||!std::isfinite(d)||!std::isfinite(ref)||!std::isfinite(k))throw std::invalid_argument("log parallax inputs must be finite and positive");return std::clamp(1/(1+k*std::log1p(d/ref)),0.0,2.0);}
double normalized_log_parallax(double p,double k){if(p<0||!(k>0)||!std::isfinite(p)||!std::isfinite(k))throw std::invalid_argument("invalid normalized log inputs");if(std::abs(k-1)<kEpsilon)return std::clamp(p,0.0,2.0);return std::clamp(std::log1p(k*p)/std::log1p(k),0.0,2.0);}
double depth_from_factor(double ref,double p){if(!(ref>0)||p<0)throw std::invalid_argument("invalid reference depth or factor");return p<=kEpsilon?std::numeric_limits<double>::infinity():ref/p;}
double depth_map_parallax(double far_p,double near_p,double d){if(!std::isfinite(far_p)||!std::isfinite(near_p)||!std::isfinite(d))throw std::invalid_argument("depth map values must be finite");return std::clamp(far_p+(near_p-far_p)*std::clamp(d,0.0,1.0),0.0,2.0);}
Vec2 layer_offset(Vec2 c,Vec2 p,Vec2 v,double t){return {-c.x*p.x+v.x*t,-c.y*p.y+v.y*t};}
Vec2 wrap_offset(Vec2 o,Vec2 t){return {positive_mod(o.x,t.x),positive_mod(o.y,t.y)};}
double pixel_snap(double x,double scale){if(!std::isfinite(x)||!(scale>0)||!std::isfinite(scale))throw std::invalid_argument("invalid pixel snap inputs");return std::round(x*scale)/scale;}
double smooth_camera(double c,double t,double s){if(!std::isfinite(c)||!std::isfinite(t)||!std::isfinite(s))throw std::invalid_argument("invalid smoothing inputs");return c+(t-c)*(1-std::clamp(s,0.0,1.0));}
double atmospheric_factor(double p,double density){if(density<0||!std::isfinite(density))throw std::invalid_argument("density cannot be negative");if(p<=kEpsilon)return 1;if(p>=1)return 0;return std::clamp(1-std::exp(-density*(1/p-1)),0.0,1.0);}
double horizon_envelope(double v,double h,double f){if(!(f>0))throw std::invalid_argument("falloff must be positive");double q=(v-h)/f;return std::exp(-q*q);}
static double lin(double c){c=std::clamp(c,0.0,1.0);return c<=.04045?c/12.92:std::pow((c+.055)/1.055,2.4);}
static double enc(double c){c=std::clamp(c,0.0,1.0);return c<=.0031308?12.92*c:1.055*std::pow(c,1/2.4)-.055;}
Color srgb_to_linear(Color c){return {lin(c.r),lin(c.g),lin(c.b),c.a};}
Color linear_to_srgb(Color c){return {enc(c.r),enc(c.g),enc(c.b),c.a};}
double focal_length_pixels(double h,double fov){if(!(h>0)||!(fov>0&&fov<3.141592653589793))throw std::invalid_argument("invalid camera FOV or height");return (h/2)/std::tan(fov/2);}
Vec2 pinhole_project(Vec3 p,double f){if(!(p.z<0))throw std::invalid_argument("point must be in front of camera");double d=-p.z;return {f*p.x/d,f*p.y/d};}
double volumetric_slice_factor(int i,int n,double spread){if(n<2||i<0||i>=n)throw std::invalid_argument("invalid slice");double t=double(i)/(n-1);return 1+(t-.5)*std::clamp(spread,.01,1.0);}
}
namespace pf {
double layer_sample_coord(double x,double cam,double p,double T){return positive_mod(x+cam*p,T);}
double circle_of_confusion(double p,double pf_,double a){return p<=kEpsilon?a:a*std::abs(p-pf_)/p;}
double motion_blur_length(double p,double v,double s,double mx){return std::min(std::abs(p*v*s),mx);}
double vignette(double u,double v,double s,double r){double q=std::hypot(u-.5,v-.5),t=std::clamp((q-.6*r)/(.4*r),0.0,1.0);return 1-s*t*t*(3-2*t);}
Color beer_lambert(Color o,Color in,double sig,double d){double T=std::exp(-std::max(0.0,sig*d));return {o.r*T+in.r*(1-T),o.g*T+in.g*(1-T),o.b*T+in.b*(1-T),o.a};}
}
