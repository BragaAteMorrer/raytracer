#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <limits>
#include <memory>
#include <stdexcept>

#include "background/solid_background.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/surface_offset.h"
#include "material/flat_shader.h"
#include "material/lambert_shader.h"
#include "material/reflective_material.h"
#include "render/fake_shading_context.h"
#include "render/tracer.h"

using Catch::Matchers::WithinAbs;

namespace {
const Colour white(1, 1, 1);
const Vector origin(0, 0, 0);
const Vector forward(0, 0, 1);
const auto grey = std::make_shared<FlatShader>(Colour(0.6, 0.6, 0.6));
// A floor point seen from above at 45 degrees.
const Hit floorHit{1, Vector(0, 0, 0), Vector(0, 1, 0), nullptr, Vector(1, -1, 0)};

void requireColour(const Colour& actual, double r, double g, double b) {
    REQUIRE_THAT(actual.r(), WithinAbs(r, 1e-12));
    REQUIRE_THAT(actual.g(), WithinAbs(g, 1e-12));
    REQUIRE_THAT(actual.b(), WithinAbs(b, 1e-12));
}

FakeShadingContext reflecting(const Colour& traced, int depth = 0) {
    return FakeShadingContext(std::vector<Light>{}, Colour(0, 0, 0), traced, depth, 5);
}
}

TEST_CASE("Zero reflectivity shades exactly like the base material") {
    const auto lambert = std::make_shared<LambertShader>(Colour(0.8, 0.6, 0.4));
    const ReflectiveMaterial reflective(lambert, 0.0);
    const FakeShadingContext context({Light(Vector(1, 5, 2), Colour(0.9, 0.8, 0.7))},
                                     Colour(0.1, 0.1, 0.1), Colour(1, 0, 0));
    const Colour expected = lambert->shade(floorHit, context);
    requireColour(reflective.shade(floorHit, context), expected.r(), expected.g(), expected.b());
}

TEST_CASE("Full reflectivity shows only what the reflected ray sees") {
    const ReflectiveMaterial mirror(grey, 1.0);
    requireColour(mirror.shade(floorHit, reflecting(Colour(1, 0, 0))), 1, 0, 0);
}

TEST_CASE("Partial reflectivity blends the base colour with the reflection") {
    const ReflectiveMaterial floor(grey, 0.4);
    requireColour(floor.shade(floorHit, reflecting(Colour(0, 0, 1))), 0.36, 0.36, 0.76);
}

TEST_CASE("A tint colours the reflection") {
    const ReflectiveMaterial pink(grey, 1.0, Colour(1, 0.6, 0.9));
    requireColour(pink.shade(floorHit, reflecting(white)), 1, 0.6, 0.9);
}

TEST_CASE("The reflected ray leaves just off the surface, mirrored, one level deeper") {
    const ReflectiveMaterial mirror(grey, 1.0);
    const FakeShadingContext context = reflecting(white, 2);
    (void)mirror.shade(floorHit, context);

    REQUIRE(context.lastTracedRay());
    const Ray ray = *context.lastTracedRay();
    CHECK(ray.origin().y() == surfaceEpsilon);
    CHECK(ray.direction().x() == 1);
    CHECK(ray.direction().y() == 1);
    CHECK(ray.direction().z() == 0);
    CHECK(context.lastTracedDepth() == 3);
}

TEST_CASE("At the maximum depth a reflective material shows only its base colour") {
    const ReflectiveMaterial mirror(grey, 1.0);
    const FakeShadingContext atLimit = reflecting(Colour(1, 0, 0), 5);
    requireColour(mirror.shade(floorHit, atLimit), 0.6, 0.6, 0.6);
    CHECK_FALSE(atLimit.lastTracedRay());
}

TEST_CASE("A reflective material accepts only a valid base, reflectivity and tint") {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK_THROWS_AS(ReflectiveMaterial(nullptr, 0.5), std::invalid_argument);
    CHECK_THROWS_AS(ReflectiveMaterial(grey, -0.1), std::invalid_argument);
    CHECK_THROWS_AS(ReflectiveMaterial(grey, 1.1), std::invalid_argument);
    CHECK_THROWS_AS(ReflectiveMaterial(grey, nan), std::invalid_argument);
    CHECK_THROWS_AS(ReflectiveMaterial(grey, 0.5, Colour(-1, 0, 0)), std::invalid_argument);
    CHECK_THROWS_AS(ReflectiveMaterial(grey, 0.5, Colour(0, nan, 0)), std::invalid_argument);
}

// --- Through the real Tracer ---

TEST_CASE("A mirror facing a red sphere shows red") {
    Scene scene;
    scene.add(std::make_unique<Plane>(Vector(0, 0, 10), Vector(0, 0, -1),
                                      std::make_shared<ReflectiveMaterial>(grey, 1.0)));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, -10), 1,
                                       std::make_shared<FlatShader>(Colour(1, 0, 0))));
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    requireColour(Tracer(scene, sky).trace(Ray(origin, forward), 0), 1, 0, 0);
}

TEST_CASE("A mirror with nothing in front of it shows the sky") {
    Scene scene;
    scene.add(std::make_unique<Plane>(Vector(0, 0, 10), Vector(0, 0, -1),
                                      std::make_shared<ReflectiveMaterial>(grey, 1.0)));
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    requireColour(Tracer(scene, sky).trace(Ray(origin, forward), 0), 0.44, 0.62, 0.85);
}

TEST_CASE("Two facing mirrors stop at the maximum depth and show the base colour") {
    const auto mirror = std::make_shared<ReflectiveMaterial>(
        std::make_shared<FlatShader>(Colour(0.2, 0.3, 0.4)), 1.0);
    Scene scene;
    scene.add(std::make_unique<Plane>(Vector(0, 0, 10), Vector(0, 0, -1), mirror));
    scene.add(std::make_unique<Plane>(Vector(0, 0, -10), Vector(0, 0, 1), mirror));
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    requireColour(Tracer(scene, sky).trace(Ray(origin, forward), 0), 0.2, 0.3, 0.4);
}

TEST_CASE("A reflective material can wrap another reflective material") {
    const auto inner = std::make_shared<ReflectiveMaterial>(grey, 0.5);
    const ReflectiveMaterial outer(inner, 0.5);
    // inner = 0.5 * 0.6 + 0.5 * 1 = 0.8; outer = 0.5 * 0.8 + 0.5 * 1 = 0.9
    requireColour(outer.shade(floorHit, reflecting(white)), 0.9, 0.9, 0.9);
}
