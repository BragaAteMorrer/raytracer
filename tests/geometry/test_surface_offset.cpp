#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "geometry/hit.h"
#include "geometry/surface_offset.h"

namespace {
void requireVector(const Vector& actual, double x, double y, double z) {
    CHECK(actual.x() == Catch::Approx(x).margin(1e-15));
    CHECK(actual.y() == Catch::Approx(y).margin(1e-15));
    CHECK(actual.z() == Catch::Approx(z).margin(1e-15));
}
}

TEST_CASE("The surface offset is one small shared constant") {
    STATIC_REQUIRE(surfaceEpsilon == 1e-6);
}

TEST_CASE("A hit on the front of a surface is lifted along its normal") {
    const Hit hit{5, Vector(0, 0, 5), Vector(0, 0, -1), nullptr, Vector(0, 0, 1)};
    requireVector(offsetFromSurface(hit), 0, 0, 5 - surfaceEpsilon);
}

TEST_CASE("A hit on the back of a surface is lifted towards the ray, against its normal") {
    const Hit hit{5, Vector(0, 0, 5), Vector(0, 0, 1), nullptr, Vector(0, 0, 1)};
    requireVector(offsetFromSurface(hit), 0, 0, 5 - surfaceEpsilon);
}

TEST_CASE("An oblique hit is lifted along the normal, not along the ray") {
    const Hit hit{1, Vector(2, 0, 3), Vector(0, 1, 0), nullptr, Vector(1, -1, 0)};
    requireVector(offsetFromSurface(hit), 2, surfaceEpsilon, 3);
}
