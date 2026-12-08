#include <catch2/catch_test_macros.hpp>
#include <sstream>
#include "scene/scene_loader.h"

namespace {
const std::string example = R"({
    "image":{"width":3,"height":3},
    "camera":{"eye":{"x":0,"y":0,"z":-1},"screenCentre":{"x":0,"y":0,"z":0},"screenWidth":2},
    "reflections":1,"ambient":0.1,"background":{"r":0.2,"g":0.4,"b":0.8},
    "sun":{"direction":{"x":0,"y":0,"z":1}},
    "objects":[{"type":"sphere","position":{"x":0,"y":0,"z":4},"radius":1,
    "material":{"colour":{"r":1,"g":0,"b":0},"reflectivity":0}}]
})";
}
TEST_CASE("Scene loader renders the client JSON structure") {
    std::istringstream input(example);
    auto loaded = loadScene(input, ".");
    CHECK(loaded.width == 3);
    CHECK(loaded.height == 3);
    const auto result = loaded.camera.render(loaded.scene, loaded.width, loaded.height);
    CHECK(result.pixel(1, 1).r() == 1);
    CHECK(result.pixel(1, 1).g() == 0);
    CHECK(result.pixel(0, 0).b() == 0.8);
}
TEST_CASE("Scene loader rejects invalid dimensions and malformed JSON") {
    std::string bad = example;
    bad.replace(bad.find("\"width\":3"), 9, "\"width\":0");
    std::istringstream invalid(bad), malformed("{");
    CHECK_THROWS(loadScene(invalid, "."));
    CHECK_THROWS(loadScene(malformed, "."));
}
