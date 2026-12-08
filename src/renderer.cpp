// 2D: seven parallax planes L0-L6, composited back to front in linear light.
#include "paint.hpp"
namespace pf {
using namespace paint;
namespace {
struct Ctx{
 Canvas&k;const Scene&s;Palette pal;Vec2 cam;double time;
 const Layer* layer(std::size_t i)const{return i<s.layers.size()?&s.layers[i]:nullptr;}
 // Screen displacement of layer i: -camera*p + drift*t (virtual pixels).
 Vec2 offset(std::size_t i)const{
  auto*l=layer(i);if(!l)return {};
  Vec2 o=layer_offset(cam,{l->factor,l->factor_y},l->drift,time);
  if(l->pixel_snap){o.x=pixel_snap(o.x);o.y=pixel_snap(o.y);}
  return o;
 }
 float period(std::size_t i)const{auto*l=layer(i);return l?float(l->tile_size.x):1024.f;}
 // Depth haze from the layer factor (zero at the reference plane).
 float haze(std::size_t i,float density)const{
  auto*l=layer(i);return l?float(atmospheric_factor(l->factor,density)*l->haze_strength):0.f;
 }
 // Calls draw(screen_x) for every visible repeat of an object at layer coordinate u.
 template<class F> void place(std::size_t i,float u,float half,F draw)const{
  float T=period(i),x=float(positive_mod(double(u)+offset(i).x+half,T))-half;
  for(float X=x;X-half<k.vw();X+=T)draw(X);
 }
};

void sky(Ctx&c){
 auto&k=c.k;const Palette&p=c.pal;float W=k.vw(),sx=p.sun_x*W,sy=p.sun_y*270;
 float Tc=c.period(1);Vec2 o=c.offset(1);
 k.shade(0,0,W,270,[&](float x,float y,C&out,float&a){
  float v=y/270;
  C col=v<.28f?mix(p.zenith,p.mid,smooth(0,.28f,v)):mix(p.mid,p.horizon,smooth(.28f,.54f,v));
  float d=std::hypot(x-sx,y-sy);
  col=col+p.sun*(.55f*std::exp(-d/38))+p.horizon*(.35f*std::exp(-d/105));
  if(p.stars>0&&v<.45f){int ix=int(x*2.2f),iy=int(y*2.2f);float h=hash(ix,iy,91);
   if(h>.9965f)col=col+C{1,1,1}*((h-.9965f)*220*(1-v*2));}
  // L1 clouds: seamless in x, lit from the side facing the sun.
  float u=float(positive_mod(double(x)-o.x,Tc)),cx=u/64.f,cy=(y-float(o.y))/17.f;int per=int(Tc/64);
  float warp=fbm(cx*2,cy,c.s.seed+3,3,per*2);
  auto dens=[&](float dy){return fbm(cx+warp,(cy+dy)*1.0f+warp*.6f,c.s.seed,6,per);};
  float n=dens(0),cover=smooth(.74f-p.cloudiness*.34f,.82f-p.cloudiness*.18f,n)*(1-smooth(.38f,.54f,v));
  if(cover>0){
   float lit=sat((n-dens(y<sy?.45f:-.45f))*5+.25f),near=std::exp(-d/170);
   C cc=mix(p.cloud_dark,p.cloud_lit,sat(lit*(.55f+near)));cc=cc+p.sun*(near*lit*.35f);
   col=mix(col,cc,cover*.94f);
  }
  float disc=c.s.mood==Mood::Storm?0.f:smooth(12.5f,10.5f,d);col=mix(col,p.sun*1.5f,disc*(1-cover*.55f));
  out=col;a=1;});
 // Birds.
 C ink=mix(p.cloud_dark,{0,0,0},.6f);
 for(int i=0;i<9;++i){float x=sx+20+hash(i,1,5)*110-30,y=55+hash(i,2,5)*38,r=2+hash(i,3,5)*3;
  float f=std::sin(float(c.time)*6+float(i))*r*.25f;
  c.place(1,x,8,[&](float X){k.stroke({X-r,y-f},{X,y+r*.3f},.3f,1.1f,ink);k.stroke({X,y+r*.3f},{X+r,y-f},1.1f,.3f,ink);});}
}

// Ridged mountain range with sun-facing slopes, snow caps and aerial haze.
void range(Ctx&c,std::size_t layer,float base,float amp,float cell,float snowline,unsigned seed,float density){
 auto&k=c.k;const Palette&p=c.pal;float T=c.period(layer),W=k.vw();Vec2 o=c.offset(layer);
 int per=std::max(1,int(T/cell));float step=T/float(per);
 auto height=[&](float u){
  float x=u/step,v=0,a=.62f;int pp=per;
  for(int i=0;i<5;++i){float n=1-std::abs(2*noise(x,.5f,seed+unsigned(i),pp)-1);v+=a*n*n;x*=2.f;pp*=2;a*=.48f;}
  return v;};
 std::vector<float> top(std::size_t(k.w)),slope(std::size_t(k.w));
 for(int i=0;i<k.w;++i){float u=float(positive_mod(double((float(i)+.5f)/k.s)-o.x,T));
  float vx=((float(i)+.5f)/k.s-p.sun_x*W)/(W*.13f);
  top[std::size_t(i)]=base+float(o.y)-height(u)*amp*(1-.55f*std::exp(-vx*vx));slope[std::size_t(i)]=height(u+2.5f)-height(u-2.5f);}
 float hz=c.haze(layer,density),sx=p.sun_x*W;
 k.shade(0,base-amp*1.15f+float(o.y),W,270,[&](float x,float y,C&out,float&a){
  int i=std::min(k.w-1,int(x*k.s));float t=top[std::size_t(i)];a=sat((y-t)*k.s+.5f);if(a<=0)return;
  float u=float(positive_mod(double(x)-o.x,T)),depth=y-t;
  // Gullies: noise sheared down the slope so light breaks into facets.
  int per2=std::max(1,int(T/(step*.14f)));float cw=T/float(per2);
  float warp=(fbm(u/cw,depth/14.f,seed+21,3,per2)-.5f)*14;
  float gl=fbm((u+depth*.8f+warp)/cw,depth/30.f,seed+20,5,per2),gr=fbm((u-depth*.8f+warp)/cw,depth/30.f,seed+22,5,per2);
  float g=gl+(gr-gl)*noise(u/(cw*4),depth/40.f,seed+23,std::max(1,per2/4));
  float facing=slope[std::size_t(i)]*(x<sx?1.f:-1.f)*3.2f;
  float lit=sat(smooth(.40f,.62f,g)*.75f+facing*.8f-.12f)*(1-smooth(amp*.25f,amp*.8f,depth));
  C col=mix(p.rock,p.rock_lit,lit*.85f);
  float cap=base+float(o.y)-amp*snowline-t;
  float sn=smooth(0,3,cap+(g-.5f)*amp*.55f-depth*.8f);
  col=mix(col,mix(mix(p.rock,p.snow,.45f),p.snow,sat(lit*1.4f)),sn);
  // Beer-Lambert haze, thickest near the horizon (Gaussian envelope).
  float env=float(horizon_envelope(y/270.0,c.s.horizon+.06,c.s.horizon_falloff*.6));
  C air=mix(p.haze,p.horizon,std::exp(-std::abs(x-sx)/90.f)*.6f);
  col=mix(col,air,sat(hz*(.3f+.7f*env)+smooth(amp*.4f,amp*1.15f,depth)*.28f));
  out=col;});
}

void mist(Ctx&c,std::size_t layer,float y0,float thick,float strength,unsigned seed){
 auto&k=c.k;float T=c.period(layer);Vec2 o=c.offset(layer);C col=mix(c.pal.haze,c.pal.horizon,.35f);
 k.shade(0,y0-thick*2,k.vw(),y0+thick*2,[&](float x,float y,C&out,float&a){
  float u=float(positive_mod(double(x)-o.x+c.time*2,T));
  float g=(y-y0-float(o.y))/thick,n=fbm(u/64.f,y/11.f,seed,5,int(T/64));
  a=strength*std::exp(-g*g)*smooth(.25f,.75f,n);out=col;});
}

void pine(Canvas&k,float x,float base,float h,C dark,C lit,float side,unsigned seed){
 k.rect(x-h*.025f,base-h*.2f,h*.05f,h*.22f,dark);
 int tiers=h>30?13:7;
 for(int i=0;i<tiers;++i){
  float t=float(i)/float(tiers),y=base-h*.1f-t*h*.82f,w=h*(.24f*(1-t)+.035f)*(.8f+hash(i,int(seed),2)*.4f),th=h*1.9f/float(tiers);
  k.fill({{x,y-th},{x+w*.45f,y-th*.35f},{x+w,y+h*.012f},{x+w*.4f,y-h*.01f},{x,y+h*.03f},{x-w*.4f,y-h*.01f},{x-w,y+h*.012f},{x-w*.45f,y-th*.35f}},dark);
  k.fill({{x,y-th},{x+side*w*.45f,y-th*.35f},{x+side*w,y+h*.012f},{x+side*w*.35f,y-h*.015f}},lit,.55f);
 }
}

// A band of rolling ground with a pine forest on it.
void forest(Ctx&c,std::size_t layer,float base,float amp,float tree,int count,float density,unsigned seed){
 auto&k=c.k;const Palette&p=c.pal;float T=c.period(layer),W=k.vw();Vec2 o=c.offset(layer);float hz=c.haze(layer,density);
 float side=p.sun_x<.5f?-1.f:1.f;
 C ground=mix(p.forest,p.haze,hz),rim=mix(mix(p.forest,p.sun,.28f),p.haze,hz);
 if(p.snowfall>0)rim=mix(p.snow,p.haze,hz);
 auto top=[&](float u){return base+float(o.y)-fbm(u/96.f,.3f,seed,4,int(T/96))*amp;};
 for(int i=0;i<count;++i){
  float u=(float(i)+hash(i,0,seed))*T/float(count),h=tree*(.55f+hash(i,1,seed)*.8f);
  float y=top(u)+hash(i,2,seed)*tree*.55f;
  c.place(layer,u,h*.3f,[&](float X){pine(k,X,y,h,ground,rim,side,unsigned(i));});
 }
 k.shade(0,base-amp+float(o.y),W,270,[&](float x,float y,C&out,float&a){
  float u=float(positive_mod(double(x)-o.x,T)),t=top(u)+tree*.35f;a=sat((y-t)*k.s);if(a<=0)return;
  float n=fbm(u/8.f,y/5.f,seed+9,4,int(T/8));
  out=mix(ground*(.65f+n*.7f),p.haze,sat(smooth(t,t+42,y)*hz*.9f));});
}

// Gothic pointed arch opening, base centred at (x,y).
void arch(Canvas&k,float x,float y,float w,float h,C col,float a=1){
 std::vector<P>v{{x-w/2,y},{x-w/2,y-h*.62f}};
 for(int i=1;i<=6;++i){float t=float(i)/6;v.push_back({x-w/2*(1-t*t),y-h*.62f-h*.38f*std::sin(t*1.5708f)});}
 for(int i=5;i>=0;--i){float t=float(i)/6;v.push_back({x+w/2*(1-t*t),y-h*.62f-h*.38f*std::sin(t*1.5708f)});}
 v.push_back({x+w/2,y});k.fill(v,col,a);
}

struct Stone{C dark,lit,trim;float side;};
// A masonry block shaded toward the sun with brick-scale variation.
void block(Canvas&k,float x,float y,float w,float h,const Stone&st){
 k.poly({{x,y},{x+w,y},{x+w,y+h},{x,y+h}},[&](float px,float py){
  float u=(px-x)/std::max(w,.1f);if(st.side<0)u=1-u;
  int row=int(py/2.2f);float br=hash(int((px+float(row%2)*2.f)/4.f),row,17);
  return mix(st.dark,st.lit,smooth(.35f,1,u)*.8f)*(.82f+br*.34f);});
 k.rect(x-1,y-1.4f,w+2,1.8f,st.trim);
}
void tower(Canvas&k,float x,float base,float w,float h,const Stone&st,C glow){
 float top=base-h;block(k,x-w/2,top,w,h,st);
 k.fill({{x-w*.62f,top},{x,top-w*1.7f},{x+w*.62f,top}},st.dark);
 k.fill({{x,top-w*1.7f},{x+st.side*w*.62f,top},{x+st.side*w*.1f,top}},st.lit,.7f);
 k.stroke({x,top-w*1.7f},{x,top-w*2.3f},.8f,.2f,st.trim);
 for(float s:{-.5f,.5f})k.fill({{x+s*w-1.2f,top+2},{x+s*w,top-w*.75f},{x+s*w+1.2f,top+2}},st.trim);
 for(float y=top+6;y<base-8;y+=11){arch(k,x,y+6,w*.26f,7,glow);k.glow(x,y+3,w*.55f,glow,.28f);}
}
void arcade(Canvas&k,float x,float base,float w,float h,int n,const Stone&st,C glow,bool lit){
 block(k,x-w/2,base-h,w,h,st);float cell=w/float(n);
 for(int i=0;i<n;++i){float cx=x-w/2+(float(i)+.5f)*cell;
  arch(k,cx,base,cell*.66f,h*.82f,st.trim);
  arch(k,cx,base,cell*.5f,h*.74f,lit&&i%3!=1?mix(st.dark,glow,.55f):st.dark*.45f);
  if(lit&&i%3!=1)k.glow(cx,base-h*.3f,cell*.8f,glow,.35f);
  k.rect(cx+cell*.45f,base-h-1,cell*.1f,h+1,st.trim,.8f);
 }
 for(float mx=x-w/2;mx<x+w/2-2;mx+=5)k.rect(mx,base-h-4,2.6f,3,st.dark);
}

void falls(Ctx&c,float x,float top,float w,float h,unsigned seed){
 auto&k=c.k;C white=mix(c.pal.snow,c.pal.haze,.2f);
 k.shade(x-w,top,x+w,top+h,[&](float px,float py,C&out,float&a){
  float t=(py-top)/h,half=w*.5f*(.75f+t*.6f),d=std::abs(px-x)/half;if(d>=1)return;
  float n=fbm((px-x)*.9f,py*.09f-float(c.time)*3,seed,4);
  out=white*(.55f+n*.75f);a=smooth(1,.6f,d)*smooth(.2f,.62f,n+.12f);});
 for(int i=0;i<14;++i){float dx=(hash(i,0,seed)-.5f)*w*3,r=3+hash(i,1,seed)*w*.7f;k.glow(x+dx,top+h-hash(i,2,seed)*5,r*1.6f,white,.5f);}
}

// L4: the citadel on its crag, with two waterfalls.
void citadel(Ctx&c){
 if(!c.s.castle)return;auto&k=c.k;const Palette&p=c.pal;float hz=c.haze(4,.12f);
 float T=c.period(4);Vec2 o=c.offset(4);float u=k.vw()*.70f;
 Stone st{mix(p.stone,p.haze,hz),mix(p.stone_lit,p.haze,hz),mix(mix(p.stone,p.stone_lit,.55f),p.haze,hz),p.sun_x<.5f?-1.f:1.f};
 float y=float(o.y);
 c.place(4,u,120,[&](float x){
  std::vector<P>crag{{x-118,262+y}};
  for(int i=0;i<=24;++i){float t=float(i)/24,px=x-108+t*216;
   float e=std::pow(std::sin(t*3.14159f),.35f);crag.push_back({px,y+212-e*58+hash(i,0,31)*8});}
  crag.push_back({x+122,262+y});
  k.poly(crag,[&](float px,float py){float uu=float(positive_mod(double(px)-o.x,T));
   float n=fbm(uu/8.f,py/22.f,44,5,int(T/8)),g=fbm(uu/4.f,py/3.f,45,3,int(T/4));
   C rock=mix(p.rock*.55f,mix(p.rock,p.rock_lit,.5f),smooth(.42f,.68f,n));
   if(g>.55f&&py<y+196)rock=mix(rock,mix(p.forest,p.sun,.12f),.7f);
   return mix(rock,p.haze,sat(hz+smooth(y+195,y+245,py)*.45f));});
  // upper keep
  tower(k,x-46,y+148,11,38,st,p.glow);tower(k,x+44,y+150,12,44,st,p.glow);
  tower(k,x-20,y+140,13,60,st,p.glow);tower(k,x+22,y+138,15,74,st,p.glow);
  block(k,x-26,y+98,40,44,st);
  k.fill({{x-28,y+98},{x-6,y+74},{x+16,y+98}},st.dark);
  arch(k,x-6,y+130,13,27,st.trim);arch(k,x-6,y+130,9,23,p.glow);k.glow(x-6,y+118,26,p.glow,.45f);
  for(int i=-1;i<=1;++i){arch(k,x-6+float(i)*11,y+110,3.4f,8,p.glow);}
  tower(k,x+2,y+100,7,26,st,p.glow);
  arcade(k,x,y+158,116,22,8,st,p.glow,true);
  tower(k,x-62,y+168,9,30,st,p.glow);tower(k,x+68,y+170,10,36,st,p.glow);
  arcade(k,x-6,y+185,150,24,9,st,p.glow,true);
  falls(c,x+36,y+183,9,52,61);falls(c,x-50,y+185,13,56,62);
  arcade(k,x+88,y+208,86,18,5,st,p.glow,false);
 });
 C leaf=mix(p.forest,p.haze,hz),rim=mix(mix(p.forest,p.sun,.3f),p.haze,hz);
 for(int i=0;i<60;++i){float du=(hash(i,0,71)-.5f)*230,yy=y+(i%3==0?188.f:214.f)+hash(i,1,71)*20,h=7+hash(i,2,71)*14;
  if((std::abs(du-36)<12||std::abs(du+50)<15))continue;
  c.place(4,u+du,8,[&](float X){pine(k,X,yy,h,leaf,rim,st.side,unsigned(i));});}
}

// River in the valley: mirrors the image above it with ripple distortion.
void river(Ctx&c,float level){
 auto&k=c.k;const Palette&p=c.pal;float W=k.vw(),T=c.period(4),y0=level+float(c.offset(4).y),sx=p.sun_x*W;
 std::vector<C> src=k.px;double ox=c.offset(4).x;
 k.shade(0,y0,W,270,[&](float x,float y,C&out,float&a){
  float d=y-y0,u=float(positive_mod(double(x)-ox,T));
  float centre=W*.48f+std::sin(d*.07f)*22,half=14+d*2.3f+fbm(d*.12f,.5f,83,3)*18;
  float edge=(half-std::abs(x-centre))/5;if(edge<=0)return;
  float r=noise(u/8.f,y*.9f+float(c.time)*2,81,int(T/8))-.5f;
  int ix=std::clamp(int((x+r*5)*k.s),0,k.w-1),iy=std::clamp(int((y0-d*1.35f+r*2)*k.s),0,k.h-1);
  C ref=src[std::size_t(iy)*std::size_t(k.w)+std::size_t(ix)];
  C col=mix(p.water,ref,.62f);
  float glint=std::exp(-std::abs(x-sx)/(9+d*.5f))*smooth(.05f,.3f,r);
  out=col+p.sun*(glint*1.1f);a=sat(edge);});
}

void foliage(Canvas&k,float x,float y,float rx,float ry,int n,C dark,C lit,float side,unsigned seed){
 for(int i=0;i<n;++i){
  float a=hash(i,0,seed)*6.2832f,r=std::sqrt(hash(i,1,seed));
  float px=x+std::cos(a)*r*rx,py=y+std::sin(a)*r*ry,s=1.1f+hash(i,2,seed)*1.9f,t=hash(i,3,seed)*3.14f;
  float edge=sat((px-x)/rx*side*.8f+r*.5f-.35f);
  float cs=std::cos(t)*s,sn=std::sin(t)*s;
  k.fill({{px-cs,py-sn},{px+sn*.5f,py-cs*.5f},{px+cs,py+sn},{px-sn*.5f,py+cs*.5f}},mix(dark,lit,hash(i,4,seed)<edge?.5f+edge*.5f:0));
 }
}

// L5: gameplay plane - the promontory and the knight.
void gameplay(Ctx&c){
 auto&k=c.k;const Palette&p=c.pal;float T=c.period(5);Vec2 o=c.offset(5);float y=float(o.y);
 C dark=p.forest*.22f,moss=mix(p.forest,p.sun,.16f),edge=mix(p.rock*.4f,p.sun,.45f);
 if(p.snowfall>0){moss=p.snow*.7f;edge=p.snow;}
 float side=p.sun_x<.5f?-1.f:1.f,hx=k.vw()*.31f;
 auto top=[&](float u){
  float d=u-hx,mesa=std::exp(-std::pow(std::abs(d+8)/42.f,4.f));
  return y+258-fbm(u/32.f,.7f,101,4,int(T/32))*17-mesa*37;};
 k.shade(0,y+195,k.vw(),270,[&](float x,float py,C&out,float&a){
  float u=float(positive_mod(double(x)-o.x,T)),t=top(u)+(fbm(u/4.f,.2f,102,3,int(T/4))-.5f)*5;
  a=sat((py-t)*k.s+.5f);if(a<=0)return;
  float n=fbm(u/16.f,py/7.f,103,5,int(T/16)),g=fbm(u/16.f,(py-1.2f)/7.f,103,5,int(T/16));
  float bevel=sat((n-g)*9);C col=mix(dark,p.rock*.6f,sat(bevel))+edge*(bevel*.12f);
  float lip=std::exp(-(py-t)/2.2f);col=mix(col,moss,smooth(7,0,py-t)*.75f);col=mix(col,edge,lip*.85f);
  out=col;});
 for(int i=0;i<360;++i){float u=(float(i)+hash(i,0,111))*T/360,h=2+hash(i,1,111)*5;
  C f=i%17==0?hex(0x9a6ad8):i%23==0?hex(0xd84a38):moss;
  c.place(5,u,6,[&](float X){float b=top(u)+2;k.stroke({X,b},{X+(hash(i,2,111)-.5f)*4,b-h},.9f,.15f,moss);
   if(i%17==0||i%23==0)k.ellipse(X,b-h,1.1f,1,f);});}
 if(!c.s.hero)return;
 c.place(5,hx,40,[&](float x){
  float g=top(hx)+1,w=std::sin(float(c.time)*2.2f)*2.5f;
  C body=dark*.8f,steel=mix(p.rock,p.sun,.2f),cape=mix(hex(0x6c1420),p.cloud_dark,.15f),rim=mix(p.sun,p.horizon,.4f);
  // legs, torso, head
  k.fill({{x-6,g},{x-3,g-19},{x+1,g-19},{x-2,g}},body);k.fill({{x+3,g},{x,g-19},{x+4,g-19},{x+7.5f,g}},body);
  k.fill({{x-5,g-18},{x-6,g-35},{x+6,g-35},{x+5,g-18}},body);
  k.ellipse(x,g-39,3.6f,4.2f,body);k.ellipse(x-.5f,g-40.5f,4,3.2f,hex(0x1c0e0a));
  k.ellipse(x+5.5f,g-33,3,2.6f,steel);
  k.stroke({x+6,g-32},{x+11,g-22},2.8f,2,body);
  // sword planted in the rock
  k.stroke({x+11,g-23},{x+17,g-2},1.6f,.5f,mix(steel,p.snow,.5f));k.stroke({x+8.4f,g-22},{x+13.6f,g-23.6f},1.1f,1.1f,rim);
  // cape
  k.poly({{x-5,g-35},{x+4,g-35},{x+3,g-25},{x+5,g-10},{x-1,g-12},{x-6,g-6},{x-11-w,g-9},{x-19-w,g-5+w*.4f},{x-14,g-17},{x-9,g-27}},
   [&](float px,float py){float fold=std::sin((px-x)*.9f+(py-g)*.28f);return cape*(.7f+.45f*fold);});
  // rim light from the sun side
  float s=side<0?-1.f:1.f;
  k.stroke({x+s*3.4f,g-41},{x+s*3.2f,g-37},.7f,.7f,rim);k.stroke({x+6,g-35},{x+5,g-19},.7f,.5f,rim);
  k.stroke({x+5,g-18},{x+7.5f,g-1},.7f,.5f,rim);k.stroke({x+3,g-33},{x+5,g-11},.8f,.5f,rim);
 });
}

// L6: foreground frame - oak, ruined arch, brazier, undergrowth. No haze.
void foreground(Ctx&c){
 auto&k=c.k;const Palette&p=c.pal;float W=k.vw(),T=c.period(6);float y=float(c.offset(6).y);
 C bark=p.forest*.13f,leaf=p.forest*.3f,lit=mix(p.forest,p.sun,.32f),rim=mix(bark,p.sun,.3f);
 if(p.snowfall>0)lit=p.snow*.65f;
 Stone st{p.stone*.16f,p.stone*.5f,mix(p.stone*.4f,p.sun,.12f),1};
 auto limb=[&](float x,P a,P m,P b,float w0,float w1){
  P prev=a;for(int i=1;i<=10;++i){float t=float(i)/10,q=1-t;
   P n{q*q*a.x+2*q*t*m.x+t*t*b.x,q*q*a.y+2*q*t*m.y+t*t*b.y};
   float wa=w0+(w1-w0)*float(i-1)/10,wb=w0+(w1-w0)*t;
   k.stroke({x+prev.x,y+prev.y},{x+n.x,y+n.y},wa,wb,bark);k.ellipse(x+n.x,y+n.y,wb*.5f,wb*.5f,bark);
   k.stroke({x+prev.x+wa*.42f,y+prev.y},{x+n.x+wb*.42f,y+n.y},.8f,.8f,rim,.7f);prev=n;}};
 c.place(6,0,190,[&](float x){
  // ruined arch behind the oak
  block(k,x+80,y+132,16,140,st);block(k,x+24,y+150,14,120,st);
  for(int i=0;i<=10;++i){float a=3.14159f*(1+float(i)/10);block(k,x+59+std::cos(a)*29-5,y+140+std::sin(a)*24-4,10,8,st);}
  for(int i=0;i<9;++i){float vx=x+34+float(i)*6;k.stroke({vx,y+122},{vx+hash(i,0,5)*4-2,y+140+hash(i,1,5)*30},1,.3f,leaf);}
  limb(x,{4,285},{36,170},{12,40},30,15);limb(x,{18,92},{60,30},{150,26},12,2);
  limb(x,{12,60},{4,10},{70,-6},12,3);limb(x,{70,38},{100,50},{118,62},4,1);limb(x,{22,250},{40,258},{72,274},13,3);
  const float cl[][4]={{14,12,50,28},{62,6,44,22},{108,16,38,20},{146,30,26,13},{36,42,30,18},{118,56,20,11},{4,60,24,26},{178,18,22,10}};
  unsigned n=200;for(auto&q:cl){foliage(k,x+q[0],y+q[1],q[2],q[3],int(q[2]*q[3]*.55f),leaf,lit,1,n++);}
 });
 c.place(6,W-26,100,[&](float x){
  limb(x,{30,285},{6,170},{20,66},13,6);limb(x,{18,120},{-6,96},{-26,92},5,1);
  foliage(k,x+16,y+52,34,30,520,leaf,lit,-1,301);foliage(k,x-18,y+86,22,12,170,leaf,lit,-1,302);
  Stone s2=st;s2.side=-1;
  block(k,x-44,y+205,12,70,s2);block(k,x+4,y+196,14,80,s2);block(k,x-46,y+196,68,11,s2);arch(k,x-14,y+270,32,58,p.forest*.06f,.5f);
  // brazier
  float bx=x-66,by=y+226,fl=std::sin(float(c.time)*11)*1.2f;
  block(k,bx-5,by,10,46,s2);k.fill({{bx-11,by-9},{bx+11,by-9},{bx+5,by},{bx-5,by}},st.trim);
  k.glow(bx,by-17,46,p.glow,.55f);
  arch(k,bx+fl*.4f,by-9,11,19+fl,p.glow*1.1f);arch(k,bx-fl*.3f,by-9,6,12,hex(0xffe27a));
  for(int i=0;i<12;++i)k.ellipse(bx+(hash(i,0,9)-.5f)*18,by-24-hash(i,1,9)*26,.55f,.55f,p.glow*1.4f);
 });
 for(int i=0;i<90;++i){
  float u=(float(i)+hash(i,0,121))*T/90,d=std::min(float(positive_mod(u+c.offset(6).x,T)),std::abs(float(positive_mod(u+c.offset(6).x,T))-W));
  float h=8+hash(i,1,121)*10+std::exp(-d/90)*22;
  c.place(6,u,26,[&](float x){
   foliage(k,x,y+274-h*.25f,14,h*.6f,60,bark,mix(leaf,lit,.5f),i%2?1.f:-1.f,unsigned(400+i));
   if(i%4==0){C f=i%8==0?hex(0xc83824):hex(0x8e66e0);if(p.snowfall>0)f=p.snow;
    for(int j=0;j<14;++j)k.ellipse(x+(hash(j,i,7)-.5f)*18,y+270-h*.7f+(hash(j,i,8)-.5f)*9,.9f,.8f,f);}
  });
 }
}

void atmosphere(Ctx&c){
 auto&k=c.k;const Palette&p=c.pal;float W=k.vw(),sx=p.sun_x*W,sy=p.sun_y*270;
 // Crepuscular rays.
 k.shade(0,0,W,270,[&](float x,float y,C&out,float&a){
  float dx=x-sx,dy=y-sy,d=std::hypot(dx,dy),ang=std::atan2(dy,dx);
  float ray=smooth(.48f,.78f,noise(ang*11,0,131)*.65f+noise(ang*29,1,132)*.35f);
  out=mix(p.sun,p.horizon,.4f);a=ray*std::exp(-d/85)*smooth(10,45,d)*.17f;});
 // Weather.
 if(p.snowfall>0)for(int i=0;i<900;++i){
  float x=float(positive_mod(hash(i,0,141)*1000+c.time*6-c.cam.x*.8,W)),y=float(positive_mod(hash(i,1,141)*270+c.time*(14+hash(i,2,141)*22),270));
  float r=.25f+std::pow(hash(i,3,141),3.f)*1.1f;k.ellipse(x,y,r,r,p.snow,.75f);}
 if(c.s.mood==Mood::Storm){
  for(int i=0;i<1100;++i){float x=float(positive_mod(hash(i,0,151)*1000-c.time*60,W)),y=float(positive_mod(hash(i,1,151)*270+c.time*300,270));
   k.stroke({x,y},{x-2,y+8},.25f,.35f,p.haze*1.6f,.4f);}
  float x=W*.8f,y=0;for(int i=0;i<16;++i){float nx=x+(hash(i,0,161)-.55f)*14,ny=y+8;
   k.stroke({x,y},{nx,ny},1.1f,.9f,{1.6f,1.6f,2.2f});k.glow(nx,ny,16,{.4f,.45f,.9f},.22f);x=nx;y=ny;}
 }
}
} // namespace

void Renderer::render_demo_scene(Image&out,const Scene&s,const Camera&cam,double t){
 const int ss=out.width<=2560?2:1;
 Canvas k(out.width*ss,out.height*ss);
 Ctx c{k,s,palette(s.mood),cam.position,t};
 sky(c);                                              // L0 + L1
 range(c,2,172,108,170,.50f,s.seed+11,.09f);          // L2 far peaks
 mist(c,2,160,8,.4f,12);
 range(c,3,196,66,128,.80f,s.seed+13,.13f);           // L3 mid ridges
 mist(c,3,180,7,.6f,13);
 forest(c,3,204,32,13,380,.11f,s.seed+17);
 mist(c,3,198,8,.8f,14);
 forest(c,4,226,30,22,230,.16f,s.seed+19);             // L4 valley forest
 mist(c,4,214,9,.6f,15);
 citadel(c);
 river(c,232);
 mist(c,4,236,7,.55f,16);
 forest(c,4,263,22,32,54,.04f,s.seed+23);
 gameplay(c);                                         // L5
 atmosphere(c);
 foreground(c);                                       // L6
 // Resolve: supersample average, vignette, filmic shoulder, sRGB.
 parallel_rows(out.height,[&](int y){
  for(int x=0;x<out.width;++x){
   C a{};for(int j=0;j<ss;++j)for(int i=0;i<ss;++i)a=a+k.at(x*ss+i,y*ss+j);
   a=a*(1.f/float(ss*ss));
   float v=float(vignette((x+.5)/out.width,(y+.5)/out.height,.42,.82));
   auto tone=[&](float q){q*=v;return q<.8f?q:.8f+.2f*(1-std::exp(-(q-.8f)/.2f));};
   Color enc=linear_to_srgb({tone(a.r),tone(a.g),tone(a.b),1});
   double d=(hash(x,y,999)-.5)/255.0; // dither against banding
   out.set(x,y,{enc.r+d,enc.g+d,enc.b+d,1});
  }});
}
Image Renderer::render(const Scene&s,const Camera&c,double t)const{Image i(s.width,s.height);render_demo_scene(i,s,c,t);return i;}
}
