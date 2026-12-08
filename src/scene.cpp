#include "parallaxforge/scene.hpp"
#include <fstream>
#include <sstream>
namespace pf {
const char* mood_name(Mood m)noexcept{constexpr const char*n[]={"sunset","dawn","night","winter","storm"};return n[std::clamp(int(m),0,4)];}
Scene forest_ruins_scene(){
 Scene s;s.name="Forest Ruins — Six Core Layers + L6 Foreground Frame";s.width=480;s.height=270;s.reference_depth=10;s.horizon=.5;s.horizon_falloff=.35;
 s.layers={
 {"L0 Sky",1000,0,0,{2048,270},{0,0},{.35,.50,.75,1},0,0,false,LayerMode::Flat,0,4},
 {"L1 Far Clouds",200,.05,.02,{2048,270},{.02,0},{.55,.59,.72,1},.2,.8,false,LayerMode::Volumetric,0,4},
 {"L2 Far Mountains",83.333,.12,.04,{2048,270},{.04,0},{.48,.53,.62,1},.3,.95,false,LayerMode::PerPixelDepth,0,2},
 {"L3 Mid Mountains",40,.25,.08,{1536,270},{.06,0},{.35,.43,.45,1},.35,.9,false,LayerMode::Flat,0,2},
 {"L4 Near Hills",22.222,.45,.15,{1536,270},{.08,0},{.22,.34,.30,1},.2,.6,false,LayerMode::ParallaxOcclusion,0,1},
 {"L5 Gameplay Plane",10,1,1,{1024,270},{0,0},{.18,.25,.19,1},0,0,true,LayerMode::Flat,0,1},
 {"L6 Foreground Frame",6.90,1.45,1.30,{3072,270},{0,0},{.10,.15,.12,1},0,0,true,LayerMode::Flat,0,1}};
 return s;
}
bool save_scene(const Scene&s,const std::string&p){std::ofstream o(p);if(!o)return false;o<<"# ParallaxForge scene v2\n"<<s.width<<' '<<s.height<<' '<<s.reference_depth<<' '<<s.horizon<<' '<<s.horizon_falloff<<' '<<s.vertical_fov<<' '<<s.log_curvature<<' '<<s.use_log_scaling<<'\n'<<s.layers.size()<<'\n';for(auto&l:s.layers)o<<l.name<<'\n'<<l.depth<<' '<<l.factor<<' '<<l.tile_size.x<<' '<<l.tile_size.y<<' '<<l.drift.x<<' '<<l.drift.y<<' '<<l.haze_density<<' '<<l.haze_strength<<' '<<l.pixel_snap<<' '<<l.factor_y<<' '<<int(l.mode)<<' '<<l.blur_scale<<' '<<l.update_interval<<'\n';o<<"look "<<int(s.mood)<<' '<<s.seed<<' '<<s.castle<<' '<<s.hero<<'\n';return bool(o);}
bool load_scene(Scene&s,const std::string&p,std::string&e){std::ifstream in(p);if(!in){e="cannot open";return false;}std::string tag,line;if(!std::getline(in,tag)||!std::getline(in,line)){e="truncated header";return false;}bool v2=tag.find("v2")!=std::string::npos;std::istringstream h(line);if(!(h>>s.width>>s.height>>s.reference_depth>>s.horizon>>s.horizon_falloff)||s.width<1||s.height<1||s.reference_depth<=0){e="invalid header";return false;}if(v2&&(!(h>>s.vertical_fov>>s.log_curvature>>s.use_log_scaling)||s.vertical_fov<=0||s.vertical_fov>=3.141592653589793||s.log_curvature<=0)){e="invalid v2 settings";return false;}std::size_t n;if(!(in>>n)||n>128){e="invalid layer count";return false;}std::getline(in,line);s.layers.clear();for(std::size_t i=0;i<n;++i){Layer l;if(!std::getline(in,l.name)||!std::getline(in,line)){e="truncated layer";return false;}std::istringstream r(line);if(!(r>>l.depth>>l.factor>>l.tile_size.x>>l.tile_size.y>>l.drift.x>>l.drift.y>>l.haze_density>>l.haze_strength>>l.pixel_snap)||l.depth<=0||l.factor<0||l.tile_size.x<=0||l.tile_size.y<=0){e="invalid layer";return false;}if(v2){int m;if(!(r>>l.factor_y>>m>>l.blur_scale>>l.update_interval)||m<0||m>3||l.update_interval<1){e="invalid layer extension";return false;}l.mode=static_cast<LayerMode>(m);}s.layers.push_back(l);}std::string k;if(in>>k&&k=="look"){int m;if(!(in>>m>>s.seed>>s.castle>>s.hero)||m<0||m>4){e="invalid look record";return false;}s.mood=static_cast<Mood>(m);}return true;}
}
