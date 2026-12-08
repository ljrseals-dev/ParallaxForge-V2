// Deterministic offline intent rules. No network, no model weights.
#include "parallaxforge/chatbot.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <vector>
namespace pf {
namespace {
std::vector<std::string> words(const std::string&m){
 std::string s;for(unsigned char c:m)s+=std::isalnum(c)?char(std::tolower(c)):' ';
 std::istringstream in(s);std::vector<std::string>w;for(std::string t;in>>t;)w.push_back(t);return w;
}
bool has(const std::vector<std::string>&w,std::initializer_list<const char*>any){
 for(auto a:any)if(std::find(w.begin(),w.end(),a)!=w.end())return true;return false;
}
std::string lower(std::string s){for(char&c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
}
std::string OfflineChatbot::model_name()const{return model_==AssistantModel::ParallaxMath?"ParallaxMath":"CinematicArtDirector";}

std::string OfflineChatbot::math_reply(const std::string&m,Scene&s){
 std::istringstream in(m);std::string cmd;in>>cmd;cmd=lower(cmd);std::ostringstream o;
 if(cmd=="layers"){for(auto&l:s.layers)o<<l.name<<"  p=("<<l.factor<<", "<<l.factor_y<<")  depth="<<l.depth<<"\n";return o.str();}
 if(cmd=="depth"){
  std::string n;double d;in>>n>>d;if(!in||!(d>0)||!std::isfinite(d))return "Usage: depth TOKEN DISTANCE   (e.g. depth hills 25)";
  for(auto&l:s.layers)if(lower(l.name).find(lower(n))!=std::string::npos){
   l.depth=d;l.factor=l.factor_y=parallax_factor(s.reference_depth,d);o<<"Updated "<<l.name<<": p = d_ref/d = "<<l.factor;return o.str();}
  return "Layer token not found. Type: layers";
 }
 if(cmd=="logscale"){double d,k;in>>d>>k;if(!in||!(d>0)||!(k>0))return "Usage: logscale DISTANCE STRENGTH";
  o<<"p_log = "<<logarithmic_parallax_factor(d,s.reference_depth,k);return o.str();}
 return "projection     x = f*X/d,  y = f*Y/d,  f_px = (H/2)/tan(FOV/2)\n"
        "parallax       p=d_ref/d,  offset = -p*camera + drift*t,  dx = -f*dC/d\n"
        "wrap / sample  W(o,T) = o - T*floor(o/T),  u = W(screen - offset, T)\n"
        "log depth      p_log = 1/(1 + k*ln(1 + d/d_ref)),  ln(1+kp)/ln(1+k)\n"
        "haze           k = 1 - exp(-rho*(1/p - 1)),  env = exp(-((v - y_h)/s)^2)\n"
        "Beer-Lambert   L = L_obj*exp(-sigma*d) + L_in*(1 - exp(-sigma*d))\n"
        "sRGB           decode at 0.04045, encode at 0.0031308, blend in linear\n"
        "depth / POM    p(u,v) = p_far + (p_near - p_far)*D(u,v); march until z >= 1-H\n"
        "lens           CoC = A*|p - p_f|/p,  blur = min(p*v*shutter, max)";
}

std::string OfflineChatbot::art_reply(const std::string&m,Scene&s){
 auto w=words(m);std::vector<std::string>did;
 if(has(w,{"seven","forest","preset","reset"})){s=forest_ruins_scene();did.push_back("loaded the seven-plane Forest Ruins preset (L6 p=1.45, 1.30)");}
 auto mood=[&](Mood v){s.mood=v;did.push_back(std::string(mood_name(v))+" lighting");};
 if(has(w,{"storm","stormy","rain","rainy","thunder","lightning"}))mood(Mood::Storm);
 else if(has(w,{"winter","snow","snowy","frozen","ice"}))mood(Mood::Winter);
 else if(has(w,{"night","moon","moonlit","midnight","stars"}))mood(Mood::Night);
 else if(has(w,{"dawn","sunrise","morning","misty"}))mood(Mood::Dawn);
 else if(has(w,{"sunset","dusk","evening","golden","dramatic","epic"}))mood(Mood::Sunset);
 bool no=has(w,{"no","without","remove","hide"});
 if(has(w,{"castle","citadel","ruins","ruin"})&&!has(w,{"forest"})){s.castle=!no;did.push_back(no?"removed the ruins":"added the ruins");}
 if(has(w,{"knight","hero","warrior","character"})){s.hero=!no;did.push_back(no?"removed the knight":"added the knight");}
 if(has(w,{"new","another","variation","shuffle","random"})){++s.seed;did.push_back("new terrain seed "+std::to_string(s.seed));}
 if(did.empty())return "Describe a scene, e.g. \"stormy night without the knight\", then: render art.png  or  render3d art.png";
 std::string out="Done: ";for(std::size_t i=0;i<did.size();++i)out+=(i?", ":"")+did[i];return out+".";
}

std::string OfflineChatbot::reply(const std::string&m,Scene&s){
 std::istringstream in(m);std::string cmd,arg;in>>cmd;cmd=lower(cmd);std::getline(in>>std::ws,arg);
 if(cmd=="model"){
  model_=lower(arg).find("math")!=std::string::npos?AssistantModel::ParallaxMath:AssistantModel::CinematicArtDirector;
  return "Switched to "+model_name()+".";
 }
 if(cmd=="help"||cmd=="?")return "Describe a scene (sunset, dawn, night, winter, storm, castle, knight, new)\nrender FILE.png | render3d FILE.png | save FILE | load FILE\nlayers | formulas | depth TOKEN DIST | logscale DIST K | camera X Y | model math|art | quit";
 if(cmd=="render"||cmd=="render3d"){
  request_={true,cmd=="render3d",arg.empty()?(cmd=="render"?"background.png":"background3d.png"):arg};
  return "Rendering "+request_.file+" ...";
 }
 if(cmd=="save")return !arg.empty()&&save_scene(s,arg)?"Scene saved.":"Save failed.";
 if(cmd=="load"){std::string e;Scene t=s;if(!load_scene(t,arg,e))return "Load error: "+e;s=t;return "Scene loaded.";}
 if(cmd=="layers"||cmd=="formulas"||cmd=="formula"||cmd=="math"||cmd=="depth"||cmd=="logscale"||model_==AssistantModel::ParallaxMath)return math_reply(m,s);
 return art_reply(m,s);
}
}
