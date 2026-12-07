#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <memory>

#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "material/flat_shader.h"

// Every Shape must honour the same Hit contract, so the renderer can treat them alike.
namespace {
const auto material = std::make_shared<FlatShader>(Colour(1, 1, 1));
// Deliberately not unit length: the hit must keep the ray's own direction.
const Ray ray(Vector(0.2, 0.3, 0), Vector(0.5, -0.25, 4));

void requireIncomingIsRayDirection(const Shape& shape) {
    const auto hit = shape.hit(ray);
    REQUIRE(hit);
    CHECK(hit->incoming.x() == Catch::Approx(ray.direction().x()));
    CHECK(hit->incoming.y() == Catch::Approx(ray.direction().y()));
    CHECK(hit->incoming.z() == Catch::Approx(ray.direction().z()));
}
}

TEST_CASE("A sphere hit records the incoming ray direction") {
    requireIncomingIsRayDirection(Sphere(Vector(0, 0, 10), 3, material));
}

TEST_CASE("A plane hit records the incoming ray direction") {
    requireIncomingIsRayDirection(Plane(Vector(0, 0, 10), Vector(0, 0, -1), material));
}

TEST_CASE("A triangle hit records the incoming ray direction") {
    requireIncomingIsRayDirection(
        Triangle(Vector(-10, -10, 10), Vector(-10, 30, 10), Vector(30, -10, 10), material));
}

TEST_CASE("A mesh hit records the incoming ray direction") {
    requireIncomingIsRayDirection(Mesh({
        Triangle(Vector(-10, -10, 10), Vector(-10, 30, 10), Vector(30, -10, 10), material)}));
}
