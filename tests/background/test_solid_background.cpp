#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <stdexcept>

#include "background/solid_background.h"

TEST_CASE("A solid background has the same colour in every direction") {
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Background& background = sky;
    CHECK(approxEqual(background.colour(Ray(Vector(0, 0, 0), Vector(0, 0, 1))),
                      Colour(0.44, 0.62, 0.85)));
    CHECK(approxEqual(background.colour(Ray(Vector(5, -2, 1), Vector(-1, 3, 0))),
                      Colour(0.44, 0.62, 0.85)));
}

TEST_CASE("A solid background colour must be finite and not negative") {
    CHECK_THROWS_AS(SolidBackground(Colour(-0.1, 0, 0)), std::invalid_argument);
    CHECK_THROWS_AS(
        SolidBackground(Colour(0, std::numeric_limits<double>::infinity(), 0)),
        std::invalid_argument);
    CHECK_THROWS_AS(
        SolidBackground(Colour(0, 0, std::numeric_limits<double>::quiet_NaN())),
        std::invalid_argument);
}
