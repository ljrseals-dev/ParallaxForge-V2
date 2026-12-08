#include "parallaxforge/chatbot.hpp"
#include "parallaxforge/renderer.hpp"
#include <cstdio>
#include <exception>
#include <filesystem>
#include <iostream>
#include <sstream>
namespace {
const char* kUsage=
 "pf-chat                         interactive offline chat\n"
 "pf-chat --render  FILE [opts]   2D seven-plane frame (.png or .ppm)\n"
 "pf-chat --render3d FILE [opts]  ray-marched 3D frame\n"
 "pf-chat --animate DIR [opts]    camera-pan PNG sequence\n"
 "opts: --mood sunset|dawn|night|winter|storm  --size WxH  --camera X  --frames N  --3d\n";
bool draw(const pf::Scene&s,const pf::Camera&c,int w,int h,bool three,double t,const std::string&file){
 pf::Image im(w,h);
 if(three)pf::Renderer::render_3d_demo(im,s,c,t);else pf::Renderer::render_demo_scene(im,s,c,t);
 return im.write(file);
}
}
int main(int argc,char**argv){
 try{
  pf::Scene s=pf::forest_ruins_scene();pf::Camera c;pf::OfflineChatbot bot;
  int w=1920,h=1080,frames=90;bool three=false;std::string mode,out;
  for(int i=1;i<argc;++i){
   std::string a=argv[i];
   auto next=[&]()->std::string{if(i+1>=argc)throw std::invalid_argument("missing value for "+a);return argv[++i];};
   if(a=="--render"||a=="--render3d"||a=="--animate"){mode=a;out=next();}
   else if(a=="--mood"){auto v=next();bool ok=false;for(int m=0;m<5;++m)if(v==pf::mood_name(static_cast<pf::Mood>(m))){s.mood=static_cast<pf::Mood>(m);ok=true;}
    if(!ok)throw std::invalid_argument("unknown mood "+v);}
   else if(a=="--size"){auto v=next();if(std::sscanf(v.c_str(),"%dx%d",&w,&h)!=2)throw std::invalid_argument("size must look like 1920x1080");}
   else if(a=="--camera")c.position.x=std::stod(next());
   else if(a=="--frames")frames=std::stoi(next());
   else if(a=="--3d")three=true;
   else{std::cout<<kUsage;return a=="--help"?0:2;}
  }
  c.position3d.x=c.position.x*.05;
  if(mode=="--animate"){
   std::filesystem::create_directories(out);
   for(int f=0;f<frames;++f){
    pf::Camera k=c;k.position.x+=f*1.2;k.position3d={f*.04,0,-f*.1};
    char name[32];std::snprintf(name,sizeof name,"frame_%04d.png",f);
    if(!draw(s,k,w,h,three,f/30.0,(std::filesystem::path(out)/name).string()))throw std::runtime_error("write failed");
   }
   std::cout<<"Wrote "<<frames<<" frames to "<<out<<"\n";return 0;
  }
  if(!mode.empty()){
   if(!draw(s,c,w,h,mode=="--render3d"||three,0,out))throw std::runtime_error("write failed: "+out);
   std::cout<<"Wrote "<<out<<"\n";return 0;
  }
  std::cout<<"ParallaxForge V2 - offline parallax chatbot. Type help.\n";
  std::string line;
  while(std::cout<<"> "<<std::flush&&std::getline(std::cin,line)){
   if(line=="quit"||line=="exit")break;
   if(line.empty())continue;
   if(line.rfind("camera ",0)==0){std::istringstream in(line.substr(7));
    if(in>>c.position.x>>c.position.y){c.position3d.x=c.position.x*.05;std::cout<<"Camera updated.\n";}else std::cout<<"Usage: camera X Y\n";continue;}
   std::cout<<"["<<bot.model_name()<<"] "<<bot.reply(line,s)<<"\n"<<std::flush;
   if(auto r=bot.take_request();r.wanted)std::cout<<(draw(s,c,w,h,r.three_d,0,r.file)?"Wrote "+r.file:"Write failed.")<<"\n";
  }
  return 0;
 }catch(const std::exception&e){std::cerr<<"error: "<<e.what()<<"\n";return 1;}
}
