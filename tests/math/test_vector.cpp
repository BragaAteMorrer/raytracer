#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "math/vector.h"
TEST_CASE("Vector operations") {
    const Vector a(1, 2, 3), b(4, 5, 6);
    CHECK((a+b).x() == 5); CHECK((a+b).y() == 7); CHECK((a+b).z() == 9);
    const auto d = Vector(-1, 4, 0) - Vector(-5, 2, 1);
    CHECK(d.x() == 4); CHECK(d.y() == 2); CHECK(d.z() == -1);
    CHECK((2*a).z() == 6); CHECK((a*2).y() == 4);
    CHECK(a.dot(b) == 32);
    const auto unit = Vector(3,4,0).normalised();
    CHECK(unit.x() == Catch::Approx(0.6)); CHECK(unit.y() == Catch::Approx(0.8));
    CHECK_THROWS(Vector(0,0,0).normalised());
}

namespace {
void requireVector(const Vector& actual, double x, double y, double z) {
    CHECK(actual.x() == Catch::Approx(x).margin(1e-12));
    CHECK(actual.y() == Catch::Approx(y).margin(1e-12));
    CHECK(actual.z() == Catch::Approx(z).margin(1e-12));
}
}

TEST_CASE("Unary minus negates every component") {
    requireVector(-Vector(1, -2, 3), -1, 2, -3);
}

TEST_CASE("Reflection mirrors a direction about a unit normal") {
    requireVector(Vector(1, -1, 0).reflect(Vector(0, 1, 0)), 1, 1, 0);
}

TEST_CASE("A ray hitting a surface head-on reflects straight back") {
    requireVector(Vector(0, 0, 5).reflect(Vector(0, 0, -1)), 0, 0, -5);
}

TEST_CASE("Reflection keeps components parallel to the surface") {
    requireVector(Vector(2, 0, 3).reflect(Vector(0, 1, 0)), 2, 0, 3);
}

TEST_CASE("Reflection preserves length") {
    const Vector direction(3, -4, 12);
    const Vector normal = Vector(1, 2, 2).normalised();
    CHECK(direction.reflect(normal).length() == Catch::Approx(direction.length()));
}

TEST_CASE("Component-wise minimum takes the smaller value per axis") {
    requireVector(componentMin(Vector(1, 5, -3), Vector(4, 2, -6)), 1, 2, -6);
}

TEST_CASE("Component-wise maximum takes the larger value per axis") {
    requireVector(componentMax(Vector(1, 5, -3), Vector(4, 2, -6)), 4, 5, -3);
}
