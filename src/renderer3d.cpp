// 3D: ray-marched mountain valley, mirror lake and SDF ruins. Real perspective parallax.
#include "paint.hpp"
#include "parallaxforge/volumetric.hpp"
namespace pf {
using namespace paint;
namespace {
struct V{float x,y,z;};
V operator+(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V operator-(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V operator*(V a,float s){return {a.x*s,a.y*s,a.z*s};}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V norm(V a){return a*(1/std::sqrt(dot(a,a)));}
struct World{
 Palette p;V sun;unsigned seed;bool castle;float time;
 float terrain(float x,float z,int oct)const{
  float v=0,a=1,fx=x*.021f,fz=z*.021f,w=1;
  for(int i=0;i<oct;++i){float n=1-std::abs(2*noise(fx,fz,seed+unsigned(i))-1);n*=n;v+=a*n*w;w=sat(n*1.6f);
   float t=fx*1.6f-fz*1.2f;fz=fx*1.2f+fz*1.6f;fx=t;a*=.5f;}
  float valley=smooth(9,62,std::abs(x-std::sin(z*.025f)*9));
  return -3.5f+v*(3+30*valley)+valley*3;
 }
 // Ruined colonnade: pairs of pillars joined by arches, flanking the water.
 float ruins(V q,float&emit)const{
  emit=0;if(!castle)return 1e9f;
  auto box=[](float x,float y,float z,float a,float b,float c){
   float dx=std::abs(x)-a,dy=std::abs(y)-b,dz=std::abs(z)-c;
   return std::hypot(std::max(dx,0.f),std::max(dy,0.f),std::max(dz,0.f))+std::min(std::max({dx,dy,dz}),0.f);};
  float d=1e9f;
  // two receding arcades
  float cell=std::clamp(std::floor((q.z+5)/-6.f),0.f,6.f),lz=q.z+8+cell*6,x=std::abs(q.x)-8.5f;
  float wall=box(x,q.y-.2f,lz,.7f,4.2f,3.05f);
  float hole=std::max(std::hypot(lz,std::max(q.y-1.2f,0.f))-2.1f,-q.y-6);
  float cut=wall;cut=std::max(cut,-hole);cut=std::max(cut,-std::max(std::abs(std::fmod(q.y+20.f,1.1f)-.55f)-.04f,.55f-std::abs(x)));
  float broken=q.y-(2.4f+hash(int(cell),q.x>0?1:0,201)*2.4f);
  d=std::max(cut,broken);
  // distant keep with towers
  V k{q.x-1.5f,q.y,q.z+78};
  float keep=box(k.x,k.y-1,k.z,7,6,3);
  keep=std::max(keep,-std::max(std::hypot(k.x,std::max(k.y-1.5f,0.f))-2.3f,std::abs(k.z-3)-1.5f));
  for(float tx:{-8.f,-4.f,4.5f,9.f}){float h=std::abs(tx)>6?9.f:13.f,rx=k.x-tx;
   keep=std::min(keep,box(rx,k.y-h*.5f+3,k.z,1.2f,h*.5f+3,1.2f));
   float roof=std::max((std::hypot(rx,k.z)*.95f+(k.y-h-3.4f)*.32f),h-k.y);keep=std::min(keep,roof);}
  if(std::abs(k.x)<2.4f&&k.y<4&&k.z<2.4f)emit=1;
  float glowbox=box(k.x,k.y-.5f,k.z-.6f,2.1f,3.4f,.3f);if(glowbox<.08f)emit=1;
  return std::min({d,keep,glowbox});
 }
 C skycolor(V d)const{
  float v=std::max(d.y,0.f),s=std::max(dot(d,sun),0.f);
  C col=v<.16f?mix(p.horizon,p.mid,v/.16f):mix(p.mid,p.zenith,smooth(.16f,.6f,v));
  col=col+p.sun*(.45f*std::pow(s,48.f))+p.horizon*(.25f*std::pow(s,6.f));
  if(d.y>.015f){
   float u=d.x/(d.y+.12f),w=d.z/(d.y+.12f);
   float n=fbm(u*.9f+time*.02f,w*1.7f,seed+50,6),n2=fbm(u*.9f+sun.x*.2f,w*1.7f+.35f,seed+50,6);
   float cov=smooth(.72f-p.cloudiness*.3f,.86f-p.cloudiness*.18f,n)*smooth(.015f,.09f,d.y);
   col=mix(col,mix(p.cloud_dark,p.cloud_lit,sat((n-n2)*5+.2f+std::pow(s,4.f)*.6f)),cov);
   if(p.stars>0&&cov<.2f){float h=hash(int(u*190),int(w*190),61);if(h>.997f)col=col+C{1,1,1}*((h-.997f)*250);}
  }
  return col+p.sun*(1.6f*smooth(.99935f,.99965f,dot(d,sun)));
 }
 // Returns hit distance or <0. kind: 0 terrain, 1 stone, 2 glow.
 float march(V o,V d,int&kind)const{
  float t=.5f,prev=t;
  for(int i=0;i<420&&t<340;++i){
   V q=o+d*t;float e,r=ruins(q,e),h=q.y-terrain(q.x,q.z,6);
   if(r<.02f){kind=e>0?2:1;return t;}
   if(h<.004f*t){
    float a=prev,b=t;for(int j=0;j<6;++j){float m=(a+b)*.5f;V s=o+d*m;(s.y>terrain(s.x,s.z,6)?a:b)=m;}
    kind=0;return b;}
   prev=t;t+=std::max(.04f,std::min({h*.42f,r*.8f,6.f}));
   if(d.y>0&&q.y>48)break;
  }
  return -1;
 }
 float shadow(V o)const{
  float t=.4f,res=1;
  for(int i=0;i<44&&t<120;++i){V q=o+sun*t;float e,h=std::min(q.y-terrain(q.x,q.z,4),ruins(q,e));
   res=std::min(res,8*h/t);if(res<0)break;t+=std::max(.35f,h*.6f);}
  return sat(res);
 }
 C surface(V o,V d,float t,int kind)const{
  V q=o+d*t;
  if(kind==2)return p.glow*1.5f;
  V n;const float e=.02f+.0015f*t;
  if(kind==1){float em;auto f=[&](V a){return ruins(a,em);};
   n=norm({f(q+V{e,0,0})-f(q-V{e,0,0}),f(q+V{0,e,0})-f(q-V{0,e,0}),f(q+V{0,0,e})-f(q-V{0,0,e})});}
  else n=norm({terrain(q.x-e,q.z,8)-terrain(q.x+e,q.z,8),2*e,terrain(q.x,q.z-e,8)-terrain(q.x,q.z+e,8)});
  C alb;
  if(kind==1){float br=hash(int(std::floor((q.x+q.z)*1.4f)),int(std::floor(q.y*2.4f)),211);alb=p.stone*(1.1f+br*.9f);}
  else{
   float g=fbm(q.x*.9f,q.z*.9f,seed+70,4);
   alb=mix(p.rock*(.8f+g*.8f),p.forest*(.7f+g),smooth(.62f,.8f,n.y+(g-.5f)*.3f)*smooth(13,6,q.y));
   alb=mix(alb,p.snow,smooth(9,15,q.y+(g-.5f)*9+(p.snowfall>0?10:0))*smooth(.45f,.75f,n.y));
  }
  float diff=std::max(dot(n,sun),0.f),sh=diff>0?shadow(q+n*.08f):0;
  C light=mix(p.sun,p.horizon,.55f)*(diff*sh*2.3f)+p.mid*(.35f+.4f*std::max(n.y,0.f))+p.horizon*(.12f*std::max(-n.z,0.f));
  C col=alb*light;
  if(kind==1)col=col+p.glow*(.9f*std::exp(-std::hypot(q.x,q.y-1,q.z+75)/7));
  return col;
 }
 C fog(C col,V o,V d,float t)const{
  float low=std::exp(-std::max(o.y+d.y*t*.7f+2,0.f)*.32f);
  C air=mix(p.haze,p.horizon,std::pow(std::max(dot(d,sun),0.f),5.f));
  Color r=beer_lambert({col.r,col.g,col.b,1},{air.r,air.g,air.b,1},.0028+.010*double(low),t);
  return {float(r.r),float(r.g),float(r.b)};
 }
 C trace(V o,V d)const{
  const float water=-2.2f;
  int kind=0;float t=march(o,d,kind);
  float tw=d.y<0?(water-o.y)/d.y:-1;
  if(tw>0&&(t<0||tw<t)){
   V q=o+d*tw;float amp=.035f;
   float nx=(fbm(q.x*.7f+time*.4f,q.z*1.4f,91,4)-.47f)*amp*2,nz=(fbm(q.x*.7f,q.z*1.4f-time*.4f,92,4)-.47f)*amp*2;
   V n=norm({nx,1,nz}),r=d-n*(2*dot(d,n));r.y=std::max(r.y,.01f);
   int k2=0;float t2=march(q+V{0,.05f,0},r,k2);
   C ref=t2<0?skycolor(r):fog(surface(q,r,t2,k2),q,r,t2);
   float fres=.25f+.75f*std::pow(1-std::max(dot(d*-1,n),0.f),4.f);
   C col=mix(p.water*.35f,ref,fres)+p.sun*(std::pow(std::max(dot(r,sun),0.f),220.f)*1.5f);
   return fog(col,o,d,tw);
  }
  if(t<0)return skycolor(d);
  return fog(surface(o,d,t,kind),o,d,t);
 }
};
}
void Renderer::render_3d_demo(Image&out,const Scene&s,const Camera&cam,double time){
 World w{palette(s.mood),{},s.seed,s.castle,float(time)};
 float az=(w.p.sun_x-.5f)*1.1f,el=(.56f-w.p.sun_y)*.9f+.04f;
 w.sun=norm({std::sin(az),std::max(el,.09f),-std::cos(az)});
 V eye{float(cam.position3d.x),2.4f+float(cam.position3d.y),9+float(cam.position3d.z)};
 float f=float(focal_length_pixels(out.height,s.vertical_fov));
 // 2x2 supersampling up to 960 px wide, otherwise one ray per pixel.
 const int ss=out.width<=960?2:1;
 parallel_rows(out.height,[&](int y){
  for(int x=0;x<out.width;++x){
   C a{};
   for(int j=0;j<ss;++j)for(int i=0;i<ss;++i){
    float px=float(x)+(float(i)+.5f)/float(ss)-float(out.width)*.5f;
    float py=float(out.height)*.5f-(float(y)+(float(j)+.5f)/float(ss));
    a=a+w.trace(eye,norm({px/f,py/f+.07f,-1}));
   }
   a=a*(1.f/float(ss*ss));
   float v=float(vignette((x+.5)/out.width,(y+.5)/out.height,.4,.82));
   auto tone=[&](float q){q*=v;return q<.75f?q:.75f+.25f*(1-std::exp(-(q-.75f)/.25f));};
   Color e=linear_to_srgb({tone(a.r),tone(a.g),tone(a.b),1});
   out.set(x,y,{e.r,e.g,e.b,1});
  }});
}

void render_3d_volumetric_demo(Image&out,const Scene&s,const Camera&cam,double time,
                               const VolumeLight&light,const VolumetricSettings&settings){
 Renderer::render_3d_demo(out,s,cam,time);
 World w{palette(s.mood),{},s.seed,s.castle,float(time)};
 float az=(w.p.sun_x-.5f)*1.1f,el=(.56f-w.p.sun_y)*.9f+.04f;
 w.sun=norm({std::sin(az),std::max(el,.09f),-std::cos(az)});
 VolumeScene volume;
 volume.signed_distance=[w](Vec3 p){
  float emission=0;
  return std::min(double(p.y-w.terrain(float(p.x),float(p.z),6)),
                  double(w.ruins({float(p.x),float(p.y),float(p.z)},emission)));
 };
 volume.density=[w](Vec3 p){
  float altitude=std::exp(-std::max(float(p.y)+1.f,0.f)*.18f);
  float variation=fbm(float(p.x)*.07f,float(p.z)*.07f,w.seed+83,4);
  return std::max(0.0,(.025+.18*double(altitude))*(.7+.6*double(variation)));
 };
 V eye{float(cam.position3d.x),2.4f+float(cam.position3d.y),9+float(cam.position3d.z)};
 const float focal=float(focal_length_pixels(out.height,s.vertical_fov));
 apply_volumetric_lighting(out,[&](int x,int y){
  float px=float(x)+.5f-float(out.width)*.5f;
  float py=float(out.height)*.5f-(float(y)+.5f);
  V direction=norm({px/focal,py/focal+.07f,-1});
  return VolumeRay{{eye.x,eye.y,eye.z},{direction.x,direction.y,direction.z}};
 },light,settings,volume);
}
}
