#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <memory>
#include <cmath>
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/lambert_shader.h"
#include "render/camera.h"
#include "render/trace.h"

namespace {
using Catch::Matchers::WithinAbs;
const auto white = std::make_shared<LambertShader>(Colour(1, 1, 1));
const Ray view(Vector(0, 0, -2), Vector(0, 0, 1));
void near(double value, double expected) {
    CHECK_THAT(value, WithinAbs(expected, 1e-9));
}
}

TEST_CASE("M3 directional sun and ambient distinguish lit and shadowed surfaces") {
    const RenderSettings settings{Colour(0.2, 0.4, 0.8), 0.2, 0, true};
    Scene scene(Light::directional(Vector(-1, 0, 1), Colour(1, 1, 1)), settings);
    scene.add(std::make_unique<Plane>(Vector(0, 0, 0), Vector(0, 0, -1), white));
    near(trace(view, scene).r(), 0.2 + 0.8 / std::sqrt(2.0));
    scene.add(std::make_unique<Sphere>(Vector(2, 0, -2), 0.5, white));
    near(trace(view, scene).r(), 0.2);
}

TEST_CASE("M3 point-light occlusion stops at the light") {
    Scene scene(Light(Vector(2, 0, -2), Colour(1, 1, 1)),
                RenderSettings{Colour(0, 0, 0), 0.2, 0, true});
    scene.add(std::make_unique<Plane>(Vector(0, 0, 0), Vector(0, 0, -1), white));
    scene.add(std::make_unique<Sphere>(Vector(4, 0, -4), 0.5, white));
    near(trace(view, scene).r(), 0.2 + 0.8 / std::sqrt(2.0));
    scene.add(std::make_unique<Sphere>(Vector(1, 0, -1), 0.3, white));
    near(trace(view, scene).r(), 0.2);
}

TEST_CASE("M3 a perfect mirror reflects the background and respects the bounce budget") {
    auto mirror = std::make_shared<LambertShader>(Colour(1, 0, 0), 1.0);
    for (unsigned budget : {0u, 1u}) {
        Scene scene(Light::directional(Vector(0, 0, 1), Colour(1, 1, 1)),
                    RenderSettings{Colour(0.2, 0.4, 0.8), 0.0, budget, true});
        scene.add(std::make_unique<Plane>(Vector(0, 0, 0), Vector(0, 0, -1), mirror));
        const auto colour = trace(view, scene);
        near(colour.r(), budget ? 0.2 : 1.0);
        near(colour.b(), budget ? 0.8 : 0.0);
    }
    CHECK_THROWS(LambertShader(Colour(1, 1, 1), 1.1));
}

TEST_CASE("M3 tiles are exact crops of a full render") {
    const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2);
    Scene scene(Light::directional(Vector(0, 0, 1), Colour(1, 1, 1)),
                RenderSettings{Colour(0.2, 0.4, 0.8), 0.1, 2, true});
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 4), 1, white));
    const auto full = camera.render(scene, 9, 7);
    for (const Tile tile : {Tile{0, 0, 4, 3}, Tile{4, 3, 5, 4}, Tile{8, 6, 1, 1}}) {
        const auto part = camera.renderTile(scene, 9, 7, tile);
        for (int y = 0; y < tile.height; ++y)
            for (int x = 0; x < tile.width; ++x) {
                const auto a = part.pixel(x, y);
                const auto b = full.pixel(tile.x + x, tile.y + y);
                CHECK(a.r() == b.r());
                CHECK(a.g() == b.g());
                CHECK(a.b() == b.b());
            }
    }
    CHECK_THROWS(camera.renderTile(scene, 9, 7, Tile{8, 6, 2, 1}));
    CHECK_THROWS(camera.renderTile(scene, 9, 7, Tile{-1, 0, 1, 1}));
    CHECK_THROWS(camera.renderTile(scene, 9, 7, Tile{0, 0, 0, 1}));
}
