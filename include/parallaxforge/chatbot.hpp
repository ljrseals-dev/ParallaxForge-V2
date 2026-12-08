#pragma once
#include "parallaxforge/scene.hpp"
#include <string>
namespace pf {
enum class AssistantModel{ParallaxMath,CinematicArtDirector};
struct RenderRequest{bool wanted{},three_d{};std::string file;};
class OfflineChatbot{
 AssistantModel model_{AssistantModel::CinematicArtDirector};
 RenderRequest request_;
 std::string math_reply(const std::string&,Scene&);
 std::string art_reply(const std::string&,Scene&);
public:
 std::string reply(const std::string&,Scene&);
 std::string model_name()const;
 RenderRequest take_request(){auto r=request_;request_={};return r;}
};
}
