#include "light/light.h"
#include <cmath>
#include "material/lambert_shader.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <memory>
#include <numbers>
#include <utility>

#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "render/camera.h"
#include "render/fake_shading_context.h"
#include "render/sequential_render.h"
#include "render/tracer.h"
#include "background/solid_background.h"

using Catch::Matchers::WithinAbs;

namespace {
const auto red = std::make_shared<LambertShader>(Colour(1, 0, 0));
const Vector forward(0, 0, 1);
const Vector origin(0, 0, 0);

// The screen camera these tests were first written for: a screen screenWidth
// wide, one unit in front of the eye at (0, 0, -1). The same rays come from
// the field of view whose half-height matches that screen on this image.
Camera screenCamera(double screenWidth, int width, int height) {
    const double halfHeight = screenWidth * height / (2.0 * width);
    return Camera(Vector(0, 0, -1), origin, Vector(0, 1, 0),
                  2 * std::atan(halfHeight) * 180 / std::numbers::pi);
}

void requireNear(double actual, double expected) {
    REQUIRE_THAT(actual, WithinAbs(expected, 1e-10));
}
}

TEST_CASE("Ray preserves the scale of its direction") {
    const Ray ray(Vector(1, 2, 3), Vector(2, -1, 4));
    const Vector point = ray.at(2);
    requireNear(point.x(), 5);
    requireNear(point.y(), 0);
    requireNear(point.z(), 11);
}

TEST_CASE("Sphere returns the nearest strictly positive root") {
    const Sphere sphere(Vector(0, 0, 10), 5, red);
    const auto front = sphere.hit(Ray(origin, Vector(0, 0, 2)));
    REQUIRE(front);
    requireNear(front->t, 2.5);
    requireNear(front->point.z(), 5);
    requireNear(front->normal.z(), -1);

    const auto inside = sphere.hit(Ray(Vector(0, 0, 8), forward));
    REQUIRE(inside);
    requireNear(inside->t, 7);
    requireNear(inside->normal.z(), 1);

    const auto tangent = sphere.hit(Ray(Vector(5, 0, 0), forward));
    REQUIRE(tangent);
    requireNear(tangent->t, 10);
    requireNear(tangent->normal.x(), 1);
    CHECK_FALSE(sphere.hit(Ray(Vector(6, 0, 0), forward)));
    CHECK_FALSE(sphere.hit(Ray(origin, Vector(0, 0, -1))));
    CHECK_FALSE(sphere.hit(Ray(Vector(0, 0, 5), Vector(0, 0, -1))));
}

TEST_CASE("Plane handles forward, parallel and backward rays") {
    const Plane floor(origin, Vector(0, 3, 0), red);
    const auto hit = floor.hit(Ray(Vector(0, 8, 0), Vector(3, -4, 0)));
    REQUIRE(hit);
    requireNear(hit->t, 2);
    requireNear(hit->point.x(), 6);
    requireNear(hit->normal.y(), 1);
    CHECK_FALSE(floor.hit(Ray(Vector(0, -1, 0), forward)));
    CHECK_FALSE(floor.hit(Ray(origin, forward)));
    CHECK_FALSE(floor.hit(Ray(Vector(0, 8, 0), Vector(0, 1, 0))));
}

TEST_CASE("Scene selects the nearest shape in either insertion order") {
    for (const bool sphereFirst : {false, true}) {
        Scene scene(Light(Vector(0, 3, -4), Colour(1, 1, 1)));
        auto sphere = std::make_unique<Sphere>(Vector(0, 0, 5), 1, red);
        auto plane = std::make_unique<Plane>(Vector(0, 0, 9), Vector(0, 0, -1), red);
        if (sphereFirst) {
            scene.add(std::move(sphere));
            scene.add(std::move(plane));
        } else {
            scene.add(std::move(plane));
            scene.add(std::move(sphere));
        }
        const auto hit = scene.nearestHit(Ray(origin, forward));
        REQUIRE(hit);
        requireNear(hit->t, 4);
        requireNear(scene.lights().front().position().z(), -4);
    }
}

TEST_CASE("Lambert shading scales every channel and clamps negative light") {
    const LambertShader orange(Colour(1, 0.5, 0.25));
    const Hit hit{1, origin, Vector(0, 0, -1), nullptr, forward};
    const Colour lit = orange.shade(hit,
        FakeShadingContext(Light(Vector(0.6, 0, -0.8), Colour(1, 1, 1))));
    requireNear(lit.r(), 0.8);
    requireNear(lit.g(), 0.4);
    requireNear(lit.b(), 0.2);
    requireNear(orange.shade(hit, FakeShadingContext(Light(forward, Colour(1, 1, 1)))).r(), 0);
    requireNear(orange.shade(hit, FakeShadingContext(Light(Vector(1, 0, 0), Colour(1, 1, 1)))).r(), 0);
}

TEST_CASE("Camera renders the independently calculated shaded plus") {
    const Camera camera = screenCamera(5, 5, 3);
    const Vector topLeft = camera.rayThroughPixel(0, 0, 5, 3).direction();
    requireNear(topLeft.x(), -2);
    requireNear(topLeft.y(), 1);
    requireNear(topLeft.z(), 1);

    Scene scene(Light(Vector(0, 0, -1), Colour(1, 1, 1)));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 6), 5, red));
    const SolidBackground black(Colour(0, 0, 0));
    const Image image = SequentialRender().render(camera, Tracer(scene, black), 5, 3);
    const double side = 1.0 / (5.0 * std::sqrt(2.0));
    const double expected[3][5] = {
        {0, 0, side, 0, 0}, {0, side, 1, side, 0}, {0, 0, side, 0, 0},
    };
    for (int row = 0; row < image.height(); ++row) {
        for (int column = 0; column < image.width(); ++column) {
            const Colour pixel = image.pixel(column, row);
            requireNear(pixel.r(), expected[row][column]);
            requireNear(pixel.g(), 0);
            requireNear(pixel.b(), 0);
        }
    }
}

TEST_CASE("Camera shows the background wherever the scene is empty") {
    const Camera camera = screenCamera(5, 4, 3);
    const Scene empty;
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Image image = SequentialRender().render(camera, Tracer(empty, sky), 4, 3);
    for (int row = 0; row < image.height(); ++row) {
        for (int column = 0; column < image.width(); ++column) {
            REQUIRE(approxEqual(image.pixel(column, row), Colour(0.44, 0.62, 0.85)));
        }
    }
}

TEST_CASE("Camera asks its ray tracer once per pixel, at depth zero") {
    class RecordingTracer final : public RayTracer {
    public:
        Colour trace(const Ray&, int depth) const override {
            ++calls;
            if (depth != 0) ++nonPrimary;
            return Colour(0.5, 0.25, 0.125);
        }
        mutable int calls = 0;
        mutable int nonPrimary = 0;
    };

    const RecordingTracer tracer;
    const Image image = SequentialRender().render(screenCamera(5, 4, 3), tracer, 4, 3);
    CHECK(tracer.calls == 12);
    CHECK(tracer.nonPrimary == 0);
    CHECK(approxEqual(image.pixel(3, 2), Colour(0.5, 0.25, 0.125)));
}

TEST_CASE("Camera rays pass through pixel centres on odd and even grids") {
    const Camera oddGrid = screenCamera(5, 5, 3);
    const Vector bottomLeft = oddGrid.rayThroughPixel(0, 2, 5, 3).direction();
    requireNear(bottomLeft.x(), -2);
    requireNear(bottomLeft.y(), -1);
    requireNear(bottomLeft.z(), 1);

    const Camera evenGrid = screenCamera(2, 512, 256);
    const Vector topRight = evenGrid.rayThroughPixel(511, 0, 512, 256).direction();
    requireNear(topRight.x(), 511.0 / 512);
    requireNear(topRight.y(), 255.0 / 512);
    requireNear(topRight.z(), 1);
}

#include "material/flat_shader.h"

TEST_CASE("Flat shader is independent of lighting direction") {
    const FlatShader shader(Colour(0.8, 0.4, 0.2));

    const Vector normal(0, 0, 1);

    const Colour front = shader.shade(
        Hit{1, origin, normal, nullptr, forward},
        FakeShadingContext(Light(Vector(0, 0, 1), Colour(1, 1, 1)))
    );

    const Colour back = shader.shade(
        Hit{1, origin, normal, nullptr, forward},
        FakeShadingContext(Light(Vector(0, 0, -1), Colour(1, 1, 1)))
    );

    CHECK(front.r() == 0.8);
    CHECK(front.g() == 0.4);
    CHECK(front.b() == 0.2);

    CHECK(back.r() == 0.8);
    CHECK(back.g() == 0.4);
    CHECK(back.b() == 0.2);
}

TEST_CASE("Shapes reject null materials") {
    CHECK_THROWS(Sphere(
        Vector(0, 0, 5), 1, nullptr
    ));

    CHECK_THROWS(Plane(
        Vector(0, -1, 0), Vector(0, 1, 0), nullptr
    ));
}

#include "light/light.h"

TEST_CASE("Point light stores its position and colour") {
    const Light light(
        Vector(1, 2, 3),
        Colour(1, 0.5, 0.25)
    );

    CHECK(light.position().x() == 1);
    CHECK(light.position().y() == 2);
    CHECK(light.position().z() == 3);

    CHECK(light.colour().r() == 1);
    CHECK(light.colour().g() == 0.5);
    CHECK(light.colour().b() == 0.25);
}

TEST_CASE("Lambert shader respects point light colour") {
    const LambertShader shader(Colour(0.8, 0.6, 0.4));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};

    const Light light(
        Vector(0, 0, 10),
        Colour(0.5, 0.25, 1)
    );

    const Colour result = shader.shade(hit, FakeShadingContext(light));

    requireNear(result.r(), 0.4);
    requireNear(result.g(), 0.15);
    requireNear(result.b(), 0.4);
}

TEST_CASE("Point light direction depends on hit position") {
    const LambertShader shader(Colour(1, 1, 1));
    const Light light(Vector(0, 0, 1), Colour(1, 1, 1));

    const Hit first{1, origin, Vector(0, 0, 1), nullptr, forward};
    const Hit second{
        1, Vector(1, 0, 0), Vector(0, 0, 1), nullptr, forward
    };

    requireNear(shader.shade(first, FakeShadingContext(light)).r(), 1);
    requireNear(shader.shade(second, FakeShadingContext(light)).r(),
                1.0 / std::sqrt(2.0));
}

TEST_CASE("Coincident light and hit produce finite black") {
    const LambertShader shader(Colour(1, 1, 1));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    const Light light(origin, Colour(1, 1, 1));

    const Colour result = shader.shade(hit, FakeShadingContext(light));

    CHECK(result.r() == 0);
    CHECK(result.g() == 0);
    CHECK(result.b() == 0);
}
