#include "parallaxforge/advanced.hpp"
#include <algorithm>
namespace pf {
bool DepthField::valid()const noexcept{return width>0&&height>0&&values.size()==std::size_t(width)*std::size_t(height);}
double DepthField::sample(double u,double v)const noexcept{
 if(!valid())return 0;u=std::clamp(u,0.0,1.0);v=std::clamp(v,0.0,1.0);
 double x=u*(width-1),y=v*(height-1);int x0=int(x),y0=int(y),x1=std::min(x0+1,width-1),y1=std::min(y0+1,height-1);double tx=x-x0,ty=y-y0;
 auto at=[&](int a,int b){return std::clamp(double(values[std::size_t(b)*width+a]),0.0,1.0);};
 double a=at(x0,y0)*(1-tx)+at(x1,y0)*tx,b=at(x0,y1)*(1-tx)+at(x1,y1)*tx;return a*(1-ty)+b*ty;
}
bool LayerRuntime::should_update()noexcept{auto n=std::max<std::uint32_t>(1,update_interval);return (frame_counter++%n)==0;}
Vec2 CameraSmoother::update(Vec2 t,double s)noexcept{if(!initialized){value=t;initialized=true;}else{value.x=smooth_camera(value.x,t.x,s);value.y=smooth_camera(value.y,t.y,s);}return value;}
PomHit trace_pom(double u,double v,Vec2 ray,int steps,const DepthField&m){PomHit o{u,v,0,false};if(!m.valid()||steps<1)return o;double du=ray.x/steps,dv=ray.y/steps,dz=1.0/steps,z=0;for(int i=0;i<steps;++i){if(z>=1-m.sample(o.u,o.v)){o.depth=z;o.hit=true;return o;}o.u-=du;o.v-=dv;z+=dz;}o.depth=z;return o;}
std::vector<double> normalized_volumetric_weights(int n){n=std::clamp(n,2,8);std::vector<double> w(static_cast<std::size_t>(n), 0.0);double sum=0;for(int i=0;i<n;++i){double t=double(i)/(n-1);w[std::size_t(i)]=std::max(.05,1-2*std::abs(t-.5));sum+=w[std::size_t(i)];}for(double&v:w)v/=sum;return w;}
}
