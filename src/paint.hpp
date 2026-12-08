// Internal helpers: noise, palettes and a linear-light supersampled canvas.
#pragma once
#include "parallaxforge/renderer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>
namespace pf::paint {
struct C{float r{},g{},b{};};
inline C operator+(C a,C b){return {a.r+b.r,a.g+b.g,a.b+b.b};}
inline C operator*(C a,float s){return {a.r*s,a.g*s,a.b*s};}
inline C operator*(C a,C b){return {a.r*b.r,a.g*b.g,a.b*b.b};}
inline C mix(C a,C b,float t){return a*(1-t)+b*t;}
inline C hex(unsigned v){auto c=srgb_to_linear({((v>>16)&255)/255.0,((v>>8)&255)/255.0,(v&255)/255.0,1});return {float(c.r),float(c.g),float(c.b)};}
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float smooth(float a,float b,float x){float t=sat((x-a)/(b-a));return t*t*(3-2*t);}
inline float hash(int x,int y=0,unsigned s=0){
 std::uint32_t h=std::uint32_t(x)*374761393u+std::uint32_t(y)*668265263u+s*2246822519u;
 h=(h^(h>>13))*1274126177u;return float((h^(h>>16))&0xffffff)/float(0xffffff);
}
// Value noise; period>0 makes x repeat every `period` lattice cells (seamless tiles).
inline float noise(float x,float y,unsigned s,int period=0){
 int ix=int(std::floor(x)),iy=int(std::floor(y));float fx=x-float(ix),fy=y-float(iy);
 auto w=[&](int i){return period>0?((i%period)+period)%period:i;};
 fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);
 float a=hash(w(ix),iy,s),b=hash(w(ix+1),iy,s),c=hash(w(ix),iy+1,s),d=hash(w(ix+1),iy+1,s);
 return a+(b-a)*fx+(c-a)*fy+(a-b-c+d)*fx*fy;
}
inline float fbm(float x,float y,unsigned s,int oct,int period=0){
 float v=0,a=.5f;for(int i=0;i<oct;++i){v+=a*noise(x,y,s+unsigned(i),period);x*=2;y*=2;period*=2;a*=.5f;}return v;
}
struct Palette{C zenith,mid,horizon,sun,cloud_dark,cloud_lit,haze,rock,rock_lit,snow,forest,stone,stone_lit,water,glow;float sun_x,sun_y,cloudiness,stars,snowfall;};
inline Palette palette(Mood m){
 switch(m){
 case Mood::Dawn:return {hex(0x2b4a86),hex(0x8f86b8),hex(0xffc9a8),hex(0xfff0d0),hex(0x6a5f8c),hex(0xffd2c0),hex(0xc3b4d0),hex(0x3d4a72),hex(0xf2b6a8),hex(0xfff0ee),hex(0x1c3a3e),hex(0x565874),hex(0xe9b9a4),hex(0x4a6c96),hex(0xffc070),.30f,.50f,.40f,0,0};
 case Mood::Night:return {hex(0x030718),hex(0x0c1c46),hex(0x2c4a80),hex(0xdce8ff),hex(0x0c1330),hex(0x5a72a8),hex(0x24406e),hex(0x101c3c),hex(0x5876ac),hex(0xa8c0ee),hex(0x07151f),hex(0x1c2844),hex(0x6880ac),hex(0x14264c),hex(0xffb04a),.68f,.20f,.30f,1,0};
 case Mood::Winter:return {hex(0x17376c),hex(0x5c86bc),hex(0xcfe0f0),hex(0xfffaf0),hex(0x6c809f),hex(0xeef4ff),hex(0xb4c8e2),hex(0x34486c),hex(0xc8d6ee),hex(0xf6f9ff),hex(0x1e3446),hex(0x55647e),hex(0xcbd6ea),hex(0x40648e),hex(0xffbc60),.40f,.34f,.45f,0,1};
 case Mood::Storm:return {hex(0x0b0f18),hex(0x252d3c),hex(0x80788a),hex(0xffd8b0),hex(0x0e121c),hex(0x686878),hex(0x4c5468),hex(0x1a2030),hex(0x6c6878),hex(0x9ca0b0),hex(0x0b1718),hex(0x24262f),hex(0x8a7a76),hex(0x222c3c),hex(0xff9838),.46f,.47f,.95f,0,0};
 default:return {hex(0x1b2a62),hex(0xa8557e),hex(0xffa42e),hex(0xfff3b0),hex(0x432c5c),hex(0xff8a3c),hex(0x8c7198),hex(0x283056),hex(0xf08a62),hex(0xffd9c4),hex(0x0f2a2c),hex(0x37374e),hex(0xe6a266),hex(0x2c4670),hex(0xffb038),.43f,.47f,.55f,0,0};
 }
}
template<class F> void parallel_rows(int h,F f){
 unsigned n=std::clamp(std::thread::hardware_concurrency(),1u,16u);
 std::vector<std::jthread> t;
 for(unsigned k=0;k<n;++k)t.emplace_back([=,&f]{for(int y=int(k);y<h;y+=int(n))f(y);});
}
struct P{float x,y;};
// Coordinates are in the 480x270 virtual space.
struct Canvas{
 int w,h;float s;std::vector<C> px;
 Canvas(int W,int H):w(W),h(H),s(float(H)/270.f),px(std::size_t(W)*std::size_t(H)){}
 float vw()const{return float(w)/s;}
 C& at(int x,int y){return px[std::size_t(y)*std::size_t(w)+std::size_t(x)];}
 void blend(int x,int y,C c,float a){C&d=at(x,y);d=mix(d,c,a);}
 // shade(virtual_x, virtual_y, color&, alpha&)
 template<class F> void shade(float x0,float y0,float x1,float y1,F f){
  int ax=std::max(0,int(x0*s)),bx=std::min(w,int(std::ceil(x1*s))),ay=std::max(0,int(y0*s)),by=std::min(h,int(std::ceil(y1*s)));
  if(ax>=bx||ay>=by)return;
  auto row=[&](int y){for(int x=ax;x<bx;++x){C c{};float a=0;f((float(x)+.5f)/s,(float(y)+.5f)/s,c,a);if(a>0)blend(x,y,c,sat(a));}};
  if((bx-ax)*(by-ay)>200000)parallel_rows(by-ay,[&](int j){row(ay+j);});
  else for(int y=ay;y<by;++y)row(y);
 }
 template<class F> void poly(const std::vector<P>&v,F color,float alpha=1){
  if(v.size()<3)return;float lo=1e9f,hi=-1e9f;for(auto&p:v){lo=std::min(lo,p.y);hi=std::max(hi,p.y);}
  std::vector<float> xs;
  for(int y=std::max(0,int(lo*s));y<std::min(h,int(std::ceil(hi*s)));++y){
   float vy=(float(y)+.5f)/s;xs.clear();
   for(std::size_t i=0,j=v.size()-1;i<v.size();j=i++)
    if((v[i].y>vy)!=(v[j].y>vy))xs.push_back((v[i].x+(vy-v[i].y)/(v[j].y-v[i].y)*(v[j].x-v[i].x))*s);
   std::sort(xs.begin(),xs.end());
   for(std::size_t i=0;i+1<xs.size();i+=2)
    for(int x=std::max(0,int(std::ceil(xs[i]-.5f)));x<std::min(w,int(std::ceil(xs[i+1]-.5f)));++x)
     blend(x,y,color((float(x)+.5f)/s,vy),alpha);
  }
 }
 void fill(const std::vector<P>&v,C c,float a=1){poly(v,[c](float,float){return c;},a);}
 void rect(float x,float y,float W,float H,C c,float a=1){fill({{x,y},{x+W,y},{x+W,y+H},{x,y+H}},c,a);}
 void ellipse(float cx,float cy,float rx,float ry,C c,float a=1){
  std::vector<P>v;for(int i=0;i<20;++i){float t=float(i)*.31415927f;v.push_back({cx+rx*std::cos(t),cy+ry*std::sin(t)});}fill(v,c,a);
 }
 void stroke(P a,P b,float w0,float w1,C c,float al=1){
  float dx=b.x-a.x,dy=b.y-a.y,l=std::hypot(dx,dy);if(l<1e-4f)return;float nx=-dy/l*.5f,ny=dx/l*.5f;
  fill({{a.x+nx*w0,a.y+ny*w0},{b.x+nx*w1,b.y+ny*w1},{b.x-nx*w1,b.y-ny*w1},{a.x-nx*w0,a.y-ny*w0}},c,al);
 }
 void glow(float cx,float cy,float r,C c,float strength){
  shade(cx-r,cy-r,cx+r,cy+r,[&](float x,float y,C&o,float&a){
   float d=std::hypot(x-cx,y-cy)/r;if(d>=1)return;o=c;a=strength*(1-d)*(1-d);});
 }
};
}
