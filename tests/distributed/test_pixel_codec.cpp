#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <stdexcept>
#include <vector>

#include "distributed/pixel_codec.h"
#include "distributed/test_tiles.h"

TEST_CASE("Pixels are quantised like the PNG saver") {
    REQUIRE(toRgb8(smallTile()) == std::vector<unsigned char>{255, 0, 0, 0, 255, 0, 0, 0, 255,
                                                              128, 64, 255, 0, 26, 230, 10, 255, 255});
    REQUIRE_THROWS_AS(toByte(std::nan("")), std::invalid_argument);
}

TEST_CASE("Bytes come back as byte / 255 and encode to the same bytes") {
    const std::vector<unsigned char> bytes = toRgb8(smallTile());
    const Image back = fromRgb8(bytes, 3, 2);
    REQUIRE(back.pixel(0, 1).r() == 128 / 255.0);
    REQUIRE(toRgb8(back) == bytes);
}

TEST_CASE("Bytes that do not fill the image are refused") {
    const std::vector<unsigned char> bytes = toRgb8(smallTile());
    REQUIRE_THROWS_AS(fromRgb8(bytes, 2, 2), std::invalid_argument);
    REQUIRE_THROWS_AS(fromRgb8({}, 0, 0), std::invalid_argument);
}
