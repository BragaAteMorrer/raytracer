#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <cmath>
#include <numbers>
#include <stdexcept>

#include "render/camera.h"

namespace {
const Vector worldUp(0, 1, 0);

double degrees(double radians) { return radians * 180.0 / std::numbers::pi; }

void requireSameDirection(const Vector& actual, const Vector& expected) {
    const Vector a = actual.normalised();
    const Vector e = expected.normalised();
    CHECK(a.x() == Catch::Approx(e.x()).margin(1e-12));
    CHECK(a.y() == Catch::Approx(e.y()).margin(1e-12));
    CHECK(a.z() == Catch::Approx(e.z()).margin(1e-12));
}
}

TEST_CASE("The centre pixel's ray points at the look-at point") {
    const Vector eye(1, 2, 3);
    const Vector lookAt(4, 0, -1);
    const Camera camera(eye, lookAt, worldUp, 60);

    const Ray ray = camera.rayThroughPixel(50, 25, 101, 51);
    requireSameDirection(ray.direction(), lookAt - eye);
    CHECK(ray.origin().x() == eye.x());
    CHECK(ray.origin().y() == eye.y());
    CHECK(ray.origin().z() == eye.z());
}

TEST_CASE("The left and right corner rays are mirror images") {
    const Vector eye(1, 2, 3);
    const Vector lookAt(4, 0, -1);
    const Vector forward = (lookAt - eye).normalised();
    const Camera camera(eye, lookAt, worldUp, 60);

    for (const int row : {0, 47}) {
        const Vector left = camera.rayThroughPixel(0, row, 64, 48).direction();
        const Vector right = camera.rayThroughPixel(63, row, 64, 48).direction();
        // Same angle with the view direction, and same height...
        CHECK(left.dot(forward) == Catch::Approx(right.dot(forward)));
        CHECK(left.length() == Catch::Approx(right.length()));
        // ...so their sum lies along the vertical plane through the view direction.
        const Vector sideways = worldUp.cross(forward).normalised();
        CHECK((left + right).dot(sideways) == Catch::Approx(0).margin(1e-12));
    }
}

TEST_CASE("A level camera puts the horizon in the middle of the image") {
    const Camera camera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), worldUp, 50);
    const Vector above = camera.rayThroughPixel(10, 539, 1920, 1080).direction();
    const Vector below = camera.rayThroughPixel(10, 540, 1920, 1080).direction();
    CHECK(above.y() > 0);
    CHECK(above.y() == Catch::Approx(-below.y()));
}

TEST_CASE("The vertical field of view spans the image height") {
    const Camera camera(Vector(0, 0, 0), Vector(0, 0, 1), worldUp, 50);
    const int height = 1080;
    const Vector top = camera.rayThroughPixel(960, 0, 1920, height).direction();
    const Vector bottom = camera.rayThroughPixel(960, height - 1, 1920, height).direction();
    // Pixel centres sit half a pixel inside the edges.
    const double tanTop = top.y() / top.z();
    const double tanBottom = bottom.y() / bottom.z();
    const double tanEdge = (tanTop - tanBottom) * height / (height - 1) / 2;
    CHECK(degrees(2 * std::atan(tanEdge)) == Catch::Approx(50));
}

TEST_CASE("At 1920 by 1080 the horizontal and vertical spreads are 16:9") {
    const Camera camera(Vector(2, 1, -3), Vector(-1, 0, 5), worldUp, 50);
    const int width = 1920;
    const int height = 1080;
    const Vector forward = (Vector(-1, 0, 5) - Vector(2, 1, -3)).normalised();
    const Vector right = worldUp.cross(forward).normalised();
    const Vector up = forward.cross(right);
    // Where a ray meets the image plane one unit in front of the eye.
    const auto across = [&](const Vector& d) { return d.dot(right) / d.dot(forward); };
    const auto upward = [&](const Vector& d) { return d.dot(up) / d.dot(forward); };

    const double horizontal =
        (across(camera.rayThroughPixel(width - 1, 540, width, height).direction()) -
         across(camera.rayThroughPixel(0, 540, width, height).direction())) *
        width / (width - 1);
    const double vertical =
        (upward(camera.rayThroughPixel(960, 0, width, height).direction()) -
         upward(camera.rayThroughPixel(960, height - 1, width, height).direction())) *
        height / (height - 1);
    CHECK(horizontal / vertical == Catch::Approx(16.0 / 9.0));
}

TEST_CASE("An up vector along the viewing direction is rejected") {
    const Vector eye(0, 0, 0);
    CHECK_THROWS_AS(Camera(eye, Vector(0, 5, 0), worldUp, 50), std::invalid_argument);
    CHECK_THROWS_AS(Camera(eye, Vector(0, -5, 0), worldUp, 50), std::invalid_argument);
    CHECK_THROWS_AS(Camera(eye, Vector(0, 0, 1), Vector(0, 0, 0), 50), std::invalid_argument);
}

TEST_CASE("A camera needs a view direction and a field of view between 0 and 180 degrees") {
    const Vector eye(0, 0, 0);
    const Vector lookAt(0, 0, 1);
    CHECK_THROWS_AS(Camera(eye, eye, worldUp, 50), std::invalid_argument);
    CHECK_THROWS_AS(Camera(eye, lookAt, worldUp, 0), std::invalid_argument);
    CHECK_THROWS_AS(Camera(eye, lookAt, worldUp, 180), std::invalid_argument);
    CHECK_THROWS_AS(Camera(eye, lookAt, worldUp, -30), std::invalid_argument);
    CHECK_THROWS_AS(Camera(eye, lookAt, worldUp, std::nan("")), std::invalid_argument);
}

TEST_CASE("An up vector that is not perpendicular is straightened") {
    // Leaning up still means "no roll": the image's up is in the up/forward plane.
    const Camera camera(Vector(0, 0, 0), Vector(0, 0, 1), Vector(0, 1, -3), 50);
    const Vector top = camera.rayThroughPixel(2, 0, 5, 5).direction();
    CHECK(top.x() == Catch::Approx(0).margin(1e-12));
    CHECK(top.y() > 0);
}
