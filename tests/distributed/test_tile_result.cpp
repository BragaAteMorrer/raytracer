#include <catch2/catch_test_macros.hpp>

#include "distributed/checksum.h"
#include "distributed/pixel_codec.h"
#include "distributed/test_tiles.h"
#include "distributed/tile_result.h"

TEST_CASE("The checksum is 32-bit FNV-1a") {
    REQUIRE(checksum({}) == 0x811c9dc5u);
    REQUIRE(checksum({'a'}) == 0xe40c292cu);
}

TEST_CASE("A result carries the tile's pixels and their checksum") {
    const ResultMessage result = makeResult(4, smallTile());
    REQUIRE(result.id == 4);
    REQUIRE(result.width == 3);
    REQUIRE(result.height == 2);
    REQUIRE(result.pixels == toRgb8(smallTile()));
    REQUIRE(result.checksum == checksum(result.pixels));
    REQUIRE(intact(result));
}

TEST_CASE("A damaged result is not intact") {
    const ResultMessage result = makeResult(1, smallTile());

    ResultMessage flipped = result;
    flipped.pixels[4] ^= 1;
    REQUIRE_FALSE(intact(flipped));

    ResultMessage shortened = result;
    shortened.pixels.pop_back();
    REQUIRE_FALSE(intact(shortened));

    ResultMessage resized = result;
    resized.width = 2;
    REQUIRE_FALSE(intact(resized));
}
