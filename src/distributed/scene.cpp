#include "distributed/scene.h"
#include "background/solid_background.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/surface_offset.h"
#include "mesh/obj_mesh_loader.h"
#include "render/tracer.h"
#include "lodepng.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <numbers>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

namespace distributed {
namespace {
[[noreturn]] void fail(const std::string& msg) { throw std::invalid_argument(msg); }
double number(const Json& j, const std::string& name) {
    if (!j.is_number() || !std::isfinite(j.get<double>())) fail(name + ": expected finite number");
    return j.get<double>();
}
int integer(const Json& j, const std::string& name, int min) {
    const double v = number(j,name);
    if (v < min || v > std::numeric_limits<int>::max() || std::floor(v)!=v)
        fail(name + ": integer outside supported range");
    return static_cast<int>(v);
}
double unit(const Json& j, const std::string& name) {
    const double v=number(j,name);
    if(v<0 || v>1) fail(name + ": expected [0,1]");
    return v;
}
double positive(const Json& j, const std::string& name) {
    const double v=number(j,name);
    if(v<=0) fail(name + ": expected positive number");
    return v;
}
void fields(const Json& j, std::initializer_list<std::string> required,
            std::initializer_list<std::string> optional, bool newer, const std::string& name) {
    if (!j.is_object()) fail(name + ": expected object");
    std::set<std::string> allowed(required);
    allowed.insert(optional.begin(), optional.end());
    for(const auto& key:required) if(!j.contains(key)) fail(name+"."+key+": required");
    for(auto it=j.begin();it!=j.end();++it) if(!allowed.contains(it.key())) {
        if(!newer) fail(name+"."+it.key()+": unknown field");
        std::cerr<<"warning: "<<name<<"."<<it.key()<<": ignored newer-minor field\n";
    }
}
Vector vector(const Json& j, bool newer, const std::string& name) {
    fields(j,{"x","y","z"},{},newer,name);
    return Vector(number(j.at("x"),name+".x"),number(j.at("y"),name+".y"),number(j.at("z"),name+".z"));
}
Colour colour(const Json& j, bool newer, const std::string& name) {
    fields(j,{"r","g","b"},{},newer,name);
    return Colour(unit(j.at("r"),name+".r"),unit(j.at("g"),name+".g"),unit(j.at("b"),name+".b"));
}
std::string string(const Json& j,const std::string& name) {
    if(!j.is_string()) fail(name+": expected string");
    return j.get<std::string>();
}
std::filesystem::path relativeModel(const std::string& name) {
    if(name.empty() || name.find('\\')!=std::string::npos || name.find(':')!=std::string::npos ||
       name.find('\0')!=std::string::npos) fail("obj: invalid relative path");
    std::filesystem::path p(name);
    if(p.has_root_path()) fail("obj: absolute path");
    for(const auto& part:p) if(part=="..") fail("obj: parent component forbidden");
    return p;
}
std::string read(const std::filesystem::path& p) {
    std::ifstream input(p,std::ios::binary);
    if(!input) throw std::runtime_error("cannot read "+p.string());
    std::ostringstream data; data<<input.rdbuf();
    if(input.bad()) throw std::runtime_error("cannot read "+p.string());
    return data.str();
}
// Isolate the client shading strategy from the earlier local point-light demo.
class ClientMaterial final : public Material {
public:
    ClientMaterial(Colour c,double r,Vector sun):_colour(c),_reflectivity(r),_sun(sun){}
    Colour shade(const Hit& hit,const ShadingContext& context) const override {
        const auto d=hit.incoming.normalised();
        const auto n=hit.normal.dot(d)>0 ? -hit.normal : hit.normal;
        const Vector origin=hit.point;
        const double diffuse=std::max(0.0,n.dot(_sun));
        const double lit=(diffuse>0 && !context.occludedDirection(origin,_sun))?diffuse:0.0;
        Colour value=_colour*(context.ambient()+Colour(lit,lit,lit));
        if(_reflectivity>0 && context.canTraceDeeper())
            value=value+_reflectivity*context.trace(Ray(origin,d.reflect(n).normalised(),1e-4),context.depth()+1);
        return value;
    }
private:
    Colour _colour;
    double _reflectivity;
    Vector _sun;
};
}
Json parseJson(const std::string& text) {
    std::vector<std::set<std::string>> keys;
    return Json::parse(text,[&](int,Json::parse_event_t event,Json& parsed){
        if(event==Json::parse_event_t::object_start) keys.emplace_back();
        else if(event==Json::parse_event_t::key && !keys.back().insert(parsed.get<std::string>()).second)
            fail("duplicate JSON field: "+parsed.get<std::string>());
        else if(event==Json::parse_event_t::object_end) keys.pop_back();
        return true;
    });
}
Bundle readBundle(const std::filesystem::path& path) {
    Bundle bundle;
    bundle.raw=read(path);
    bundle.scene=parseJson(bundle.raw);
    const auto root=std::filesystem::canonical(std::filesystem::absolute(path).parent_path());
    const auto& objects=bundle.scene.at("objects");
    if(!objects.is_array()) fail("objects: expected array");
    for(const auto& object:objects) if(object.at("type")=="mesh") {
        const auto name=string(object.at("obj"),"obj");
        if(bundle.assets.contains(name)) continue;
        const auto model=std::filesystem::canonical(root/relativeModel(name));
        auto a=root.begin(), b=model.begin();
        for(;a!=root.end();++a,++b) if(b==model.end()||*a!=*b) fail("obj: path escapes scene directory");
        if(!std::filesystem::is_regular_file(model)) fail("obj: not a regular file");
        bundle.assets.emplace(name,read(model));
    }
    return bundle;
}
LoadedScene loadScene(const Json& j,const Assets& assets) {
    if(!j.is_object()) fail("scene: expected object");
    bool newer=false;
    if(j.contains("version")) {
        const auto version=string(j.at("version"),"version");
        if(!std::regex_match(version,std::regex("1\\.[0-9]+"))) fail("version: unknown or invalid major");
        newer=version.substr(2).find_first_not_of('0')!=std::string::npos;
    }
    fields(j,{"image","camera","reflections","ambient","background","sun","objects"},{"version"},newer,"scene");
    const auto& image=j.at("image");
    fields(image,{"width","height"},{},newer,"image");
    const int width=integer(image.at("width"),"image.width",1),height=integer(image.at("height"),"image.height",1);
    const auto& cam=j.at("camera");
    fields(cam,{"eye","screenCentre","screenWidth"},{},newer,"camera");
    const auto eye=vector(cam.at("eye"),newer,"camera.eye");
    const auto centre=vector(cam.at("screenCentre"),newer,"camera.screenCentre");
    const double screenWidth=positive(cam.at("screenWidth"),"camera.screenWidth");
    const double distance=(centre-eye).length();
    if(!(distance>0) || !std::isfinite(distance)) fail("camera: invalid screen distance");
    const double fov=2*std::atan((screenWidth/2)*(static_cast<double>(height)/width)/distance)*180/std::numbers::pi;
    Camera camera(eye,centre,Vector(0,1,0),fov);
    const auto& sunlight=j.at("sun");
    fields(sunlight,{"direction"},{},newer,"sun");
    const Vector sun=-vector(sunlight.at("direction"),newer,"sun.direction").normalised();
    const double ambient=unit(j.at("ambient"),"ambient");
    Scene scene;
    scene.setAmbient(Colour(ambient,ambient,ambient));
    const auto& objects=j.at("objects");
    if(!objects.is_array()) fail("objects: expected array");
    std::set<std::string> used;
    for(const auto& o:objects) {
        const auto type=string(o.at("type"),"object.type");
        if(type=="sphere") fields(o,{"type","position","material","radius"},{"name"},newer,"sphere");
        else if(type=="plane") fields(o,{"type","position","material","normal"},{"name"},newer,"plane");
        else if(type=="mesh") fields(o,{"type","position","material","obj"},{"name"},newer,"mesh");
        else fail("object.type: unknown type "+type);
        if(o.contains("name")) string(o.at("name"),"object.name");
        const auto pos=vector(o.at("position"),newer,"object.position");
        const auto& m=o.at("material");
        fields(m,{"colour","reflectivity"},{},newer,"material");
        auto material=std::make_shared<ClientMaterial>(colour(m.at("colour"),newer,"material.colour"),unit(m.at("reflectivity"),"material.reflectivity"),sun);
        if(type=="sphere") scene.add(std::make_unique<Sphere>(pos,positive(o.at("radius"),"radius"),material));
        else if(type=="plane") scene.add(std::make_unique<Plane>(pos,vector(o.at("normal"),newer,"normal"),material));
        else {
            const auto name=string(o.at("obj"),"obj");
            relativeModel(name);
            const auto found=assets.find(name);
            if(found==assets.end()) fail("obj: missing asset "+name);
            used.insert(name);
            std::istringstream input(found->second);
            scene.add(std::make_unique<Mesh>(ObjMeshLoader().load(input,material,Transform::translation(pos))));
        }
    }
    if(used.size()!=assets.size()) fail("unexpected model assets");
    return {std::move(scene),std::move(camera),colour(j.at("background"),newer,"background"),width,height,integer(j.at("reflections"),"reflections",0)};
}
unsigned char rgbByte(double value) {
    if(!std::isfinite(value)) fail("non-finite RGB");
    return static_cast<unsigned char>(255*std::clamp(value,0.0,1.0));
}
Bytes renderTile(const LoadedScene& loaded,const Tile& t) {
    if(t.x<0||t.y<0||t.width<1||t.height<1||t.x>loaded.width-t.width||t.y>loaded.height-t.height)
        fail("task: rectangle outside image");
    Bytes result;
    result.reserve(static_cast<std::size_t>(t.width)*t.height*3);
    const SolidBackground sky(loaded.background);
    const Tracer tracer(loaded.scene,sky,loaded.reflections);
    for(int y=t.y;y<t.y+t.height;++y) for(int x=t.x;x<t.x+t.width;++x) {
        const auto ray=loaded.camera.rayThroughPixel(x,y,loaded.width,loaded.height);
        const auto c=tracer.trace(Ray(ray.origin(),ray.direction().normalised()),0);
        result.insert(result.end(),{rgbByte(c.r()),rgbByte(c.g()),rgbByte(c.b())});
    }
    return result;
}
void writeRgbPng(const std::filesystem::path& path,const Bytes& bytes,int width,int height) {
    if(width<1||height<1||bytes.size()!=static_cast<std::size_t>(width)*height*3) fail("PNG size mismatch");
    const unsigned err=lodepng::encode(path.string(),bytes,width,height,LCT_RGB,8);
    if(err) throw std::runtime_error(lodepng_error_text(err));
}
}
