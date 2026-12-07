#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "colour/colour.h"

using Catch::Matchers::WithinAbs;

namespace {
void requireColour(const Colour& actual, double r, double g, double b) {
    REQUIRE_THAT(actual.r(), WithinAbs(r, 1e-12));
    REQUIRE_THAT(actual.g(), WithinAbs(g, 1e-12));
    REQUIRE_THAT(actual.b(), WithinAbs(b, 1e-12));
}
}

TEST_CASE("Colours add channel by channel") {
    requireColour(Colour(0.1, 0.2, 0.3) + Colour(0.4, 0.5, 0.6), 0.5, 0.7, 0.9);
}

TEST_CASE("Colour addition does not clamp, so light can accumulate") {
    requireColour(Colour(0.8, 0.9, 1.0) + Colour(0.5, 0.5, 0.5), 1.3, 1.4, 1.5);
}

TEST_CASE("Colours multiply channel by channel") {
    requireColour(Colour(0.5, 1.0, 0.2) * Colour(0.4, 0.3, 1.0), 0.2, 0.3, 0.2);
}

TEST_CASE("Multiplying by white leaves a colour unchanged") {
    requireColour(Colour(0.3, 0.6, 0.9) * Colour(1, 1, 1), 0.3, 0.6, 0.9);
}

TEST_CASE("A colour scales by a factor on either side") {
    requireColour(Colour(0.2, 0.4, 0.6) * 0.5, 0.1, 0.2, 0.3);
    requireColour(0.5 * Colour(0.2, 0.4, 0.6), 0.1, 0.2, 0.3);
}

TEST_CASE("Colours within the tolerance are approximately equal") {
    REQUIRE(approxEqual(Colour(0.5, 0.5, 0.5), Colour(0.5 + 1e-10, 0.5, 0.5 - 1e-10)));
    REQUIRE(approxEqual(Colour(0.5, 0.5, 0.5), Colour(0.55, 0.45, 0.5), 0.1));
}

TEST_CASE("Colours differing in any channel beyond the tolerance are not equal") {
    REQUIRE_FALSE(approxEqual(Colour(0.5, 0.5, 0.5), Colour(0.6, 0.5, 0.5)));
    REQUIRE_FALSE(approxEqual(Colour(0.5, 0.5, 0.5), Colour(0.5, 0.6, 0.5)));
    REQUIRE_FALSE(approxEqual(Colour(0.5, 0.5, 0.5), Colour(0.5, 0.5, 0.6)));
}
