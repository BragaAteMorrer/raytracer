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
