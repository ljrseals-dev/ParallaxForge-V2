#include "parallaxforge/math.hpp"
#include "parallaxforge/advanced.hpp"
#include "parallaxforge/scene.hpp"
#include "parallaxforge/renderer.hpp"
#include "parallaxforge/chatbot.hpp"
#include <cmath>
#include <cstdio>
#include <iostream>
#include <stdexcept>
static int n=0;static void ck(bool b,const char*m){++n;if(!b)throw std::runtime_error(m);}static bool near(double a,double b){return std::abs(a-b)<1e-7;}
int main(){try{using namespace pf;
 ck(near(parallax_factor(10,20),.5),"linear depth");ck(near(positive_mod(-125,100),75),"negative wrap");ck(near(layer_offset({100,50},{.5,.25}).x,-50),"offset x");ck(near(layer_offset({100,50},{.5,.25}).y,-12.5),"offset y");
 ck(near(atmospheric_factor(1,1),0),"haze reference");ck(atmospheric_factor(.5,1)>0,"haze mid");ck(near(horizon_envelope(.5,.5,.1),1),"horizon");
 ck(near(logarithmic_parallax_factor(10,10,.5),1/(1+.5*std::log(2.0))),"log map");
 ck(near(depth_map_parallax(.05,1.45,1),1.45),"depth map");ck(near(pixel_snap(5.8),6),"snap");ck(near(smooth_camera(0,10,.2),8),"smooth");ck(near(volumetric_slice_factor(0,4,.25),.875),"slice");
 DepthField d{2,2,{0,0,1,1}};ck(d.valid(),"depth field");ck(near(d.sample(.5,.5),.5),"bilinear");auto w=normalized_volumetric_weights(4);double sum=0;for(double x:w)sum+=x;ck(near(sum,1),"weights sum");
 LayerRuntime gate;gate.update_interval=3;ck(gate.should_update()&&!gate.should_update(),"gate");
 auto scene=forest_ruins_scene();ck(scene.layers.size()==7,"six plus L6");ck(scene.width==480&&scene.height==270,"viewport");ck(near(scene.layers[6].factor,1.45)&&near(scene.layers[6].factor_y,1.3),"L6 factors");ck(scene.layers[6].tile_size.x==3072&&scene.layers[6].tile_size.y==270,"L6 wide tile");
 ck(near(focal_length_pixels(270,scene.vertical_fov),focal_length_pixels(270,1.0471975512)),"focal");ck(near(pinhole_project({2,1,-10},100).x,20),"pinhole");
 const std::string f="test.pfscene";ck(save_scene(scene,f),"save");Scene loaded;std::string e;ck(load_scene(loaded,f,e),"load");ck(loaded.layers.size()==7,"roundtrip");std::remove(f.c_str());
 Image im(40,30);Renderer::render_demo_scene(im,scene,Camera{},0);ck(im.pixels.size()==3600,"2d buffer");
 Image im3(40,30);Renderer::render_3d_demo(im3,scene,Camera{},0);ck(im3.pixels.size()==3600,"3d buffer");
 OfflineChatbot bot;bot.reply("model math",scene);ck(bot.model_name()=="ParallaxMath","model one");ck(bot.reply("formulas",scene).find("p=d_ref")!=std::string::npos,"math chatbot");bot.reply("model art",scene);ck(bot.model_name()=="CinematicArtDirector","model two");
 // Direction: after the camera moves +100, content on a p=0.5 layer must appear 50 px further LEFT.
 ck(near(layer_sample_coord(300,0,.5,1024),layer_sample_coord(250,100,.5,1024)),"scroll direction");
 ck(near(layer_sample_coord(10,2048,.5,1024),10),"seamless period");
 ck(near(circle_of_confusion(1,1,2),0)&&circle_of_confusion(.5,1,2)>0,"coc");
 ck(near(motion_blur_length(0,100,.5,20),0)&&near(motion_blur_length(1,100,.5,20),20),"motion blur");
 ck(near(vignette(.5,.5,.5,.8),1),"vignette");
 ck(near(beer_lambert({1,0,0,1},{0,0,1,1},1,0).r,1)&&beer_lambert({1,0,0,1},{0,0,1,1},1,50).b>.999,"beer lambert");
 bot.reply("stormy scene without the knight",scene);ck(scene.mood==Mood::Storm&&!scene.hero,"prompt parsing");
 bot.reply("render3d a.png",scene);auto rq=bot.take_request();ck(rq.wanted&&rq.three_d&&rq.file=="a.png","render request");
 ck(save_scene(scene,f)&&load_scene(loaded,f,e)&&loaded.mood==Mood::Storm&&!loaded.hero,"look roundtrip");std::remove(f.c_str());
 Image a(160,90),b(160,90);Renderer::render_demo_scene(a,scene,Camera{},0);Renderer::render_demo_scene(b,scene,Camera{},0);ck(a.pixels==b.pixels,"deterministic 2d");
 Camera moved;moved.position.x=40;Renderer::render_demo_scene(b,scene,moved,0);ck(a.pixels!=b.pixels,"camera moves 2d");
 ck(a.write("t.png"),"png");std::remove("t.png");
 std::cout<<"PASS "<<n<<" assertions\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
