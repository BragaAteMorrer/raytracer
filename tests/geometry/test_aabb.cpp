#include <catch2/catch_test_macros.hpp>

#include <limits>

#include "geometry/aabb.h"
#include "geometry/ray.h"

namespace {
constexpr double infinity = std::numeric_limits<double>::infinity();

const Aabb unitBox(Vector(-1, -1, -1), Vector(1, 1, 1));

void requireVector(const Vector& actual, double x, double y, double z) {
    CHECK(actual.x() == x);
    CHECK(actual.y() == y);
    CHECK(actual.z() == z);
}
}

TEST_CASE("A box keeps its corners whatever order they are given in") {
    const Aabb box(Vector(1, -2, 3), Vector(-1, 2, -3));
    requireVector(box.min(), -1, -2, -3);
    requireVector(box.max(), 1, 2, 3);
}

TEST_CASE("A ray through the box hits it") {
    CHECK(unitBox.hit(Ray(Vector(0, 0, -5), Vector(0, 0, 1)), 0, infinity));
    CHECK(unitBox.hit(Ray(Vector(-5, -4, -3), Vector(5, 4, 3)), 0, infinity));
}

TEST_CASE("A ray that misses the box does not hit it") {
    CHECK_FALSE(unitBox.hit(Ray(Vector(0, 5, -5), Vector(0, 0, 1)), 0, infinity));
    CHECK_FALSE(unitBox.hit(Ray(Vector(-5, 0, -5), Vector(1, 0, 0.1)), 0, infinity));
}

TEST_CASE("A box behind the ray is not hit") {
    CHECK_FALSE(unitBox.hit(Ray(Vector(0, 0, 5), Vector(0, 0, 1)), 0, infinity));
}

TEST_CASE("A box beyond the ray's interval is not hit") {
    CHECK_FALSE(unitBox.hit(Ray(Vector(0, 0, -5), Vector(0, 0, 1)), 0, 3));
}

TEST_CASE("A ray starting inside the box hits it") {
    CHECK(unitBox.hit(Ray(Vector(0, 0, 0), Vector(0, 0, 1)), 0, infinity));
    CHECK(unitBox.hit(Ray(Vector(0.5, 0.5, 0.5), Vector(-1, 2, 3)), 0, infinity));
}

TEST_CASE("Rays parallel to an axis are handled without dividing by zero") {
    SECTION("inside the slab, the ray hits") {
        CHECK(unitBox.hit(Ray(Vector(0.5, 0.5, -5), Vector(0, 0, 1)), 0, infinity));
    }
    SECTION("outside the slab, the ray misses") {
        CHECK_FALSE(unitBox.hit(Ray(Vector(2, 0, -5), Vector(0, 0, 1)), 0, infinity));
        CHECK_FALSE(unitBox.hit(Ray(Vector(0, -2, -5), Vector(0, 0, 1)), 0, infinity));
    }
    SECTION("exactly on a slab boundary, the ray grazes the box and hits") {
        CHECK(unitBox.hit(Ray(Vector(1, 0, -5), Vector(0, 0, 1)), 0, infinity));
    }
    SECTION("a negative zero direction behaves like a positive one") {
        CHECK(unitBox.hit(Ray(Vector(0, 0, -5), Vector(-0.0, -0.0, 1)), 0, infinity));
        CHECK_FALSE(unitBox.hit(Ray(Vector(2, 0, -5), Vector(-0.0, 0, 1)), 0, infinity));
    }
}

TEST_CASE("The union of two boxes encloses both") {
    const Aabb a(Vector(-1, 0, 2), Vector(1, 3, 4));
    const Aabb b(Vector(0, -2, -1), Vector(5, 1, 3));
    const Aabb both = unite(a, b);
    requireVector(both.min(), -1, -2, -1);
    requireVector(both.max(), 5, 3, 4);
}

TEST_CASE("The union of a box with a box inside it is the outer box") {
    const Aabb inner(Vector(0, 0, 0), Vector(0.5, 0.5, 0.5));
    const Aabb both = unite(unitBox, inner);
    requireVector(both.min(), -1, -1, -1);
    requireVector(both.max(), 1, 1, 1);
}
