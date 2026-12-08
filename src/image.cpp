#include "parallaxforge/renderer.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>
namespace pf {
Image::Image(int w,int h):width(w),height(h){
 if(w<=0||h<=0||w>7680||h>4320)throw std::invalid_argument("invalid dimensions");
 pixels.resize(std::size_t(w)*std::size_t(h)*3);
}
void Image::set(int x,int y,Color c){
 if(x<0||y<0||x>=width||y>=height)return;
 auto i=(std::size_t(y)*std::size_t(width)+std::size_t(x))*3;
 auto q=[](double v){return std::uint8_t(std::clamp(v,0.0,1.0)*255+.5);};
 pixels[i]=q(c.r);pixels[i+1]=q(c.g);pixels[i+2]=q(c.b);
}
Color Image::get(int x,int y)const{
 if(x<0||y<0||x>=width||y>=height)return {};
 auto i=(std::size_t(y)*std::size_t(width)+std::size_t(x))*3;
 return {pixels[i]/255.0,pixels[i+1]/255.0,pixels[i+2]/255.0,1};
}
bool Image::write_ppm(const std::string&p)const{
 std::ofstream o(p,std::ios::binary);if(!o)return false;
 o<<"P6\n"<<width<<' '<<height<<"\n255\n";
 o.write(reinterpret_cast<const char*>(pixels.data()),std::streamsize(pixels.size()));return bool(o);
}
// Dependency-free PNG: zlib stream made of stored (uncompressed) deflate blocks.
bool Image::write_png(const std::string&p)const{
 std::ofstream o(p,std::ios::binary);if(!o)return false;
 using Bytes=std::vector<std::uint8_t>;
 std::array<std::uint32_t,256> T{};
 for(std::uint32_t n=0;n<256;++n){auto c=n;for(int k=0;k<8;++k)c=(c&1)?0xedb88320u^(c>>1):c>>1;T[n]=c;}
 auto be=[](Bytes&b,std::uint32_t v){for(int s=24;s>=0;s-=8)b.push_back(std::uint8_t(v>>s));};
 auto chunk=[&](const char*type,const Bytes&data){
  Bytes b;be(b,std::uint32_t(data.size()));b.insert(b.end(),type,type+4);b.insert(b.end(),data.begin(),data.end());
  std::uint32_t c=0xffffffffu;for(std::size_t i=4;i<b.size();++i)c=T[(c^b[i])&255]^(c>>8);
  be(b,c^0xffffffffu);o.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));
 };
 o.write("\x89PNG\r\n\x1a\n",8);
 Bytes h;be(h,std::uint32_t(width));be(h,std::uint32_t(height));h.insert(h.end(),{8,2,0,0,0});chunk("IHDR",h);
 Bytes raw;const std::size_t row=std::size_t(width)*3;
 for(int y=0;y<height;++y){raw.push_back(0);auto s=pixels.begin()+std::ptrdiff_t(std::size_t(y)*row);raw.insert(raw.end(),s,s+std::ptrdiff_t(row));}
 Bytes z{0x78,0x01};std::uint32_t a=1,b=0;
 for(auto v:raw){a=(a+v)%65521;b=(b+a)%65521;}
 for(std::size_t at=0;at<raw.size();){
  auto n=std::min<std::size_t>(65535,raw.size()-at);
  z.push_back(at+n==raw.size()?1:0);
  z.push_back(std::uint8_t(n));z.push_back(std::uint8_t(n>>8));z.push_back(std::uint8_t(~n));z.push_back(std::uint8_t((~n)>>8));
  z.insert(z.end(),raw.begin()+std::ptrdiff_t(at),raw.begin()+std::ptrdiff_t(at+n));at+=n;
 }
 be(z,(b<<16)|a);chunk("IDAT",z);chunk("IEND",{});return bool(o);
}
bool Image::write(const std::string&p)const{return p.ends_with(".ppm")?write_ppm(p):write_png(p);}
}
