#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <memory>

#include "background/solid_background.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/surface_offset.h"
#include "material/lambert_shader.h"
#include "render/fake_shading_context.h"
#include "render/tracer.h"

using Catch::Matchers::WithinAbs;

namespace {
const Colour white(1, 1, 1);
const SolidBackground black(Colour(0, 0, 0));
const auto matte = std::make_shared<LambertShader>(white);

void requireColour(const Colour& actual, double r, double g, double b) {
    REQUIRE_THAT(actual.r(), WithinAbs(r, 1e-12));
    REQUIRE_THAT(actual.g(), WithinAbs(g, 1e-12));
    REQUIRE_THAT(actual.b(), WithinAbs(b, 1e-12));
}

const Hit facingUp{1, Vector(0, 0, 0), Vector(0, 1, 0), nullptr, Vector(0, -1, 0)};
}

// --- Lambert asks the context which lights are visible ---

TEST_CASE("Lambert skips a light the context reports as blocked") {
    const LambertShader shader(white);
    FakeShadingContext context({Light(Vector(0, 10, 0), Colour(0.5, 0, 0)),
                                Light(Vector(0, 20, 0), Colour(0, 0.25, 0))},
                               Colour(0.1, 0.1, 0.1));
    context.block(Vector(0, 10, 0));
    requireColour(shader.shade(facingUp, context), 0.1, 0.35, 0.1);
}

TEST_CASE("Lambert with every light blocked shows only the ambient light") {
    const LambertShader shader(Colour(1, 0.5, 0));
    FakeShadingContext context({Light(Vector(0, 10, 0), white)}, Colour(0.2, 0.2, 0.2));
    context.block(Vector(0, 10, 0));
    requireColour(shader.shade(facingUp, context), 0.2, 0.1, 0);
}

TEST_CASE("Lambert asks about shadows from just off the surface") {
    FakeShadingContext context({Light(Vector(0, 10, 0), white)});
    (void)LambertShader(white).shade(facingUp, context);
    REQUIRE(context.lastShadowOrigin());
    CHECK(context.lastShadowOrigin()->y() == Catch::Approx(surfaceEpsilon));
}

// --- Tracer answers occlusion queries from the scene ---

TEST_CASE("A sphere between a point and the light blocks it") {
    Scene scene;
    scene.add(std::make_unique<Sphere>(Vector(0, 5, 0), 1, matte));
    CHECK(Tracer(scene, black).occluded(Vector(0, 0, 0), Vector(0, 10, 0)));
}

TEST_CASE("A sphere further away than the light does not block it") {
    Scene scene;
    scene.add(std::make_unique<Sphere>(Vector(0, 15, 0), 1, matte));
    CHECK_FALSE(Tracer(scene, black).occluded(Vector(0, 0, 0), Vector(0, 10, 0)));
}

TEST_CASE("A sphere beside the path to the light does not block it") {
    Scene scene;
    scene.add(std::make_unique<Sphere>(Vector(3, 5, 0), 1, matte));
    CHECK_FALSE(Tracer(scene, black).occluded(Vector(0, 0, 0), Vector(0, 10, 0)));
}

TEST_CASE("Nothing is blocked in an empty scene") {
    const Scene scene;
    CHECK_FALSE(Tracer(scene, black).occluded(Vector(0, 0, 0), Vector(0, 10, 0)));
}

TEST_CASE("A lit point on a sphere is not shadowed by that same sphere") {
    Scene scene;
    scene.add(std::make_unique<Sphere>(Vector(0.3, -0.2, 5), 1.7, matte));
    const Vector light(-3, 4, -10);
    const Tracer tracer(scene, black);

    int checked = 0;
    for (int i = -20; i <= 20; ++i) {
        for (int j = -20; j <= 20; ++j) {
            const auto hit = scene.nearestHit(Ray(Vector(0, 0, 0), Vector(i * 0.017, j * 0.017, 1)));
            if (!hit || hit->normal.dot(light - hit->point) <= 0.0) {
                continue;
            }
            ++checked;
            REQUIRE_FALSE(tracer.occluded(offsetFromSurface(*hit), light));
        }
    }
    CHECK(checked > 100);
}

// --- End to end: a sphere casts a shadow on the floor ---

TEST_CASE("A sphere casts a shadow on the floor beneath it") {
    const Ray down(Vector(0, 1, 5), Vector(0, -1, 0));
    auto shaded = [&down](const Vector& sphereCentre) {
        Scene scene(Light(Vector(0, 10, 5), white));
        scene.setAmbient(Colour(0.1, 0.1, 0.1));
        scene.add(std::make_unique<Plane>(Vector(0, 0, 0), Vector(0, 1, 0), matte));
        scene.add(std::make_unique<Sphere>(sphereCentre, 1, matte));
        return Tracer(scene, black).trace(down, 0);
    };
    requireColour(shaded(Vector(0, 3, 5)), 0.1, 0.1, 0.1);
    requireColour(shaded(Vector(5, 3, 5)), 1.1, 1.1, 1.1);
}
