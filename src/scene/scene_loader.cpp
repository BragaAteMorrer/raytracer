#include "scene/scene_loader.h"
#include <cmath>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <nlohmann/json.hpp>
#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/lambert_shader.h"

namespace {
using Json = nlohmann::json;
double number(const Json& value) {
    if (!value.is_number()) throw std::invalid_argument("Expected a JSON number");
    const double n = value.get<double>();
    if (!std::isfinite(n)) throw std::invalid_argument("Non-finite scene value");
    return n;
}
int integer(const Json& value, int minimum, int maximum) {
    if (!value.is_number_integer()) throw std::invalid_argument("Expected a JSON integer");
    const double n = number(value);
    if (n < minimum || n > maximum) throw std::invalid_argument("Scene integer outside supported range");
    return static_cast<int>(n);
}
double unit(const Json& value) {
    const double n = number(value);
    if (n < 0 || n > 1) throw std::invalid_argument("Scene colour/material channel outside [0,1]");
    return n;
}
Vector vector(const Json& j) {
    return Vector(number(j.at("x")), number(j.at("y")), number(j.at("z")));
}
Colour colour(const Json& j) {
    return Colour(unit(j.at("r")), unit(j.at("g")), unit(j.at("b")));
}
std::filesystem::path assetPath(const std::filesystem::path& root, const std::string& name) {
    const std::filesystem::path relative(name);
    if (relative.empty() || relative.has_root_path()) throw std::invalid_argument("OBJ path must be relative");
    const auto base = std::filesystem::weakly_canonical(root);
    const auto path = std::filesystem::weakly_canonical(base / relative);
    auto a = base.begin(), b = path.begin();
    for (; a != base.end(); ++a, ++b)
        if (b == path.end() || *a != *b) throw std::invalid_argument("OBJ escapes scene directory");
    return path;
}
}

LoadedScene loadScene(std::istream& input, const std::filesystem::path& assetRoot) {
    const auto j = Json::parse(input);
    const auto& image = j.at("image");
    const int width = integer(image.at("width"), 1, std::numeric_limits<int>::max());
    const int height = integer(image.at("height"), 1, std::numeric_limits<int>::max());
    const auto& c = j.at("camera");
    Camera camera(vector(c.at("eye")), vector(c.at("screenCentre")), number(c.at("screenWidth")));
    RenderSettings settings{colour(j.at("background")), unit(j.at("ambient")),
                            static_cast<unsigned>(integer(j.at("reflections"), 0, 64)), true};
    Scene scene(Light::directional(vector(j.at("sun").at("direction")), Colour(1, 1, 1)), settings);
    const auto& objects = j.at("objects");
    if (!objects.is_array()) throw std::invalid_argument("Scene objects must be an array");
    for (const auto& object : objects) {
        const auto type = object.at("type").get<std::string>();
        const auto position = vector(object.at("position"));
        const auto& m = object.at("material");
        const auto material = std::make_shared<LambertShader>(colour(m.at("colour")), unit(m.at("reflectivity")));
        if (type == "sphere")
            scene.add(std::make_unique<Sphere>(position, number(object.at("radius")), material));
        else if (type == "plane")
            scene.add(std::make_unique<Plane>(position, vector(object.at("normal")), material));
        else if (type == "mesh") {
            const auto path = assetPath(assetRoot, object.at("obj").get<std::string>());
            std::ifstream obj(path);
            if (!obj) throw std::runtime_error("Cannot open OBJ: " + path.string());
            scene.add(std::make_unique<Mesh>(obj, position, material));
        } else throw std::invalid_argument("Unknown object type: " + type);
    }
    return LoadedScene{camera, std::move(scene), width, height};
}

LoadedScene loadScene(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open scene: " + path.string());
    return loadScene(input, std::filesystem::absolute(path).parent_path());
}
