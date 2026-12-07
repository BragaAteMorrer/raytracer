#include <catch2/catch_test_macros.hpp>

#include <limits>

#include "scene/scene.h"

namespace {
const Colour white(1, 1, 1);
}

TEST_CASE("An empty scene has no lights and a black ambient") {
    const Scene scene;
    CHECK(scene.lights().empty());
    CHECK(approxEqual(scene.ambient(), Colour(0, 0, 0)));
}

TEST_CASE("A scene built from one light starts with that light") {
    const Scene scene(Light(Vector(1, 2, 3), white));
    REQUIRE(scene.lights().size() == 1);
    CHECK(scene.lights().front().position().z() == 3);
}

TEST_CASE("Adding a light keeps the existing ones in order") {
    Scene scene(Light(Vector(1, 0, 0), white));
    scene.addLight(Light(Vector(2, 0, 0), Colour(0.5, 0.5, 0.5)));
    REQUIRE(scene.lights().size() == 2);
    CHECK(scene.lights()[0].position().x() == 1);
    CHECK(scene.lights()[1].position().x() == 2);
}

TEST_CASE("The ambient light is stored and returned") {
    Scene scene;
    scene.setAmbient(Colour(0.1, 0.2, 0.3));
    CHECK(approxEqual(scene.ambient(), Colour(0.1, 0.2, 0.3)));
}

TEST_CASE("Ambient light must be finite and not negative") {
    Scene scene;
    CHECK_THROWS_AS(scene.setAmbient(Colour(-0.1, 0, 0)), std::invalid_argument);
    CHECK_THROWS_AS(
        scene.setAmbient(Colour(0, std::numeric_limits<double>::infinity(), 0)),
        std::invalid_argument);
    CHECK_THROWS_AS(
        scene.setAmbient(Colour(0, 0, std::numeric_limits<double>::quiet_NaN())),
        std::invalid_argument);
}
