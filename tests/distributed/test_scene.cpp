#include "distributed/scene.h"
#include <stdexcept>
#include <iostream>
using namespace distributed;
void require(bool ok) { if(!ok) throw std::runtime_error("RFC scene regression"); }
template<class F> void rejects(F f) { bool bad=false; try{f();}catch(const std::exception&){bad=true;}require(bad); }
int main() {
    const auto flat=parseJson(R"({"image":{"width":5,"height":3},"camera":{"eye":{"x":0,"y":0,"z":-1},"screenCentre":{"x":0,"y":0,"z":0},"screenWidth":1},"reflections":0,"ambient":0.1,"background":{"r":0.5,"g":0.25,"b":0.75},"sun":{"direction":{"x":1,"y":-1.5,"z":0.8}},"objects":[]})");
    const auto scene=loadScene(flat,{});
    const auto all=renderTile(scene,{0,0,5,3});
    require(all.size()==45);
    for(size_t i=0;i<all.size();i+=3) require(all[i]==127 && all[i+1]==63 && all[i+2]==191);
    const auto tile=renderTile(scene,{3,1,2,2});
    require(tile.size()==12);
    require(rgbByte(0.45)==114 && rgbByte(0.62)==158 && rgbByte(0.85)==216);
    rejects([&]{parseJson(R"({"a":1,"a":2})");});
    rejects([&]{auto j=flat;j["typo"]=1;loadScene(j,{});});
    rejects([&]{auto j=flat;j["version"]="2.0";loadScene(j,{});});
    auto newer=flat;newer["version"]="1.3";newer["fog"]=0.2;loadScene(newer,{});
    rejects([&]{renderTile(scene,{4,0,2,1});});
    std::cout<<"Scene validation, exact flat RGB and tile bounds OK\n";
}
