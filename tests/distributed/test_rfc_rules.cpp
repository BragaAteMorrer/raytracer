#include <catch2/catch_test_macros.hpp>
#include "distributed/scene.h"
#include <cmath>

using namespace distributed;
namespace {
Json vec(double x,double y,double z){return {{"x",x},{"y",y},{"z",z}};}
Json colour(double r,double g,double b){return {{"r",r},{"g",g},{"b",b}};}
Json material(double r,double g,double b,double reflectivity){
    return {{"colour",colour(r,g,b)},{"reflectivity",reflectivity}};
}
Json base(){
    return {{"image",{{"width",1},{"height",3}}},
            {"camera",{{"eye",vec(0,0,-1)},{"screenCentre",vec(0,0,0)},{"screenWidth",1}}},
            {"reflections",1},{"ambient",0.1},{"background",colour(0.45,0.62,0.85)},
            {"sun",{{"direction",vec(1,-1.5,0.8)}}},{"objects",Json::array()}};
}
Bytes bottom(const Json& j,const Assets& assets={}){
    const auto loaded=loadScene(j,assets);
    return renderTile(loaded,{0,2,1,1});
}
}
TEST_CASE("RFC client floor check pixel distinguishes additive reflection from weighted blending"){
    auto j=base();
    j["objects"].push_back({{"type","plane"},{"position",vec(0,-1,0)},{"normal",vec(0,1,0)},
                           {"material",material(0.5,0.5,0.5,0.3)}});
    // Analytic inputs: local = .5*(.1+1.5/sqrt(3.89)); reflection = .3*sky.
    CHECK(bottom(j)==Bytes{144,157,174});
    j["reflections"]=0;
    CHECK(bottom(j)==Bytes{109,109,109});
    j["reflections"]=1;
    // At P=(0,-1,0), a reflective but opaque sphere on the way to the sun.
    const double n=std::sqrt(3.89);
    j["objects"].push_back({{"type","sphere"},{"position",vec(-2/n,-1+3/n,-1.6/n)},{"radius",0.2},
                           {"material",material(0.2,0.2,0.2,1)}});
    CHECK(bottom(j)==Bytes{47,60,77});
}
TEST_CASE("RFC geometric triangle normals are independent of winding at a visible surface"){
    auto j=base();j["image"]["height"]=1;j["reflections"]=0;
    j["sun"]["direction"]=vec(0,0,1);
    j["objects"].push_back({{"type","mesh"},{"position",vec(0,0,1)},{"obj","mesh.obj"},
                           {"material",material(0.5,0.25,0.75,0)}});
    const std::string vertices="v -1 -1 0\nv 1 -1 0\nv 0 1 0\n";
    const auto a=loadScene(j,{{"mesh.obj",vertices+"f 1 2 3\n"}});
    const auto b=loadScene(j,{{"mesh.obj",vertices+"f -1 -2 -3\n"}});
    const auto pa=renderTile(a,{0,0,1,1}),pb=renderTile(b,{0,0,1,1});
    CHECK(pa==pb);
    CHECK(pa==Bytes{140,70,210});
}
TEST_CASE("RFC rejects invalid nested fields and zero vectors, but accepts newer minor fields"){
    auto j=base();
    j["background"]["r"]=1.2;CHECK_THROWS(loadScene(j,{}));
    j=base();j["sun"]["direction"]=vec(0,0,0);CHECK_THROWS(loadScene(j,{}));
    j=base();j["camera"]["screenCentre"]=vec(0,1,-1);CHECK_THROWS(loadScene(j,{}));
    j=base();j["camera"]["misspelling"]=true;CHECK_THROWS(loadScene(j,{}));
    j["version"]="1.2";CHECK_NOTHROW(loadScene(j,{}));
    CHECK_THROWS(parseJson(R"({"camera":{"eye":1,"eye":2}})"));
}
TEST_CASE("RFC tile coordinates agree with full-image rendering on a non-uniform scene"){
    auto j=base();j["image"]={{"width",7},{"height",5}};
    j["objects"].push_back({{"type","plane"},{"position",vec(0,-1,0)},{"normal",vec(0,1,0)},
                           {"material",material(0.5,0.5,0.5,0.3)}});
    const auto s=loadScene(j,{});
    const auto full=renderTile(s,{0,0,7,5}),tile=renderTile(s,{4,2,3,3});
    for(int y=0;y<3;++y)for(int x=0;x<3;++x)for(int channel=0;channel<3;++channel)
        CHECK(tile[(y*3+x)*3+channel]==full[((y+2)*7+x+4)*3+channel]);
}

TEST_CASE("Secondary intersection threshold skips a near hit but keeps farther geometry") {
    auto j=base();j["image"]["height"]=1;j["reflections"]=0;
    j["objects"].push_back({{"type","sphere"},{"position",vec(0,0,1.00005)},{"radius",1.0},
                           {"material",material(1,1,1,0)}});
    const auto loaded=loadScene(j,{});
    const Ray ray(Vector(0,0,0),Vector(0,0,1),1e-4);
    const auto hit=loaded.scene.nearestHit(ray);
    REQUIRE(hit);
    CHECK(hit->t>2.0);
    j["objects"]=Json::array();
    j["objects"].push_back({{"type","mesh"},{"position",vec(0,0,0)},{"obj","mesh.obj"},
                           {"material",material(1,1,1,0)}});
    const auto mesh=loadScene(j,{{"mesh.obj","v -1 -1 0.00005\nv 1 -1 0.00005\nv 0 1 0.00005\nv -1 -1 2\nv 1 -1 2\nv 0 1 2\nf 1 2 3\nf 4 5 6\n"}});
    const auto meshHit=mesh.scene.nearestHit(ray);
    REQUIRE(meshHit);
    CHECK(meshHit->t==2.0);
}

TEST_CASE("Scene dimensions and malformed JSON from the historical loader regression") {
    auto j=base();
    j["image"]["width"]=0; CHECK_THROWS(loadScene(j,{}));
    CHECK_THROWS(parseJson("{"));
    j=base();j["image"]["height"]=1.5;CHECK_THROWS(loadScene(j,{}));
    j=base();j["objects"].push_back({{"type","mesh"},{"position",vec(0,0,0)},{"obj","../mesh.obj"},
        {"material",material(1,1,1,0)}});CHECK_THROWS(loadScene(j,{{"../mesh.obj",""}}));
}
