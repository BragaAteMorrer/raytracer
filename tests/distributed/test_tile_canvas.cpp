#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "distributed/tile_canvas.h"

namespace {
Image filled(int width, int height, double grey) {
    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            image.setPixel(column, row, Colour(grey, grey, grey));
        }
    }
    return image;
}
}

TEST_CASE("A new canvas is black") {
    const TileCanvas canvas(3, 2);
    REQUIRE(canvas.image().width() == 3);
    REQUIRE(canvas.image().height() == 2);
    REQUIRE(canvas.image().pixel(2, 1).r() == 0.0);
}

TEST_CASE("A painted tile lands at its place and nowhere else") {
    TileCanvas canvas(4, 3);
    canvas.paint(1, 1, filled(2, 2, 0.5));
    REQUIRE(canvas.image().pixel(1, 1).g() == 0.5);
    REQUIRE(canvas.image().pixel(2, 2).g() == 0.5);
    REQUIRE(canvas.image().pixel(0, 0).g() == 0.0);
    REQUIRE(canvas.image().pixel(3, 1).g() == 0.0);
    REQUIRE(canvas.image().pixel(1, 0).g() == 0.0);
}

TEST_CASE("A tile that does not fit is refused") {
    TileCanvas canvas(4, 3);
    REQUIRE_THROWS_AS(canvas.paint(3, 0, filled(2, 1, 1)), std::invalid_argument);
    REQUIRE_THROWS_AS(canvas.paint(0, 2, filled(1, 2, 1)), std::invalid_argument);
    REQUIRE_THROWS_AS(canvas.paint(-1, 0, filled(1, 1, 1)), std::invalid_argument);
    REQUIRE(canvas.image().pixel(3, 0).r() == 0.0);
}

TEST_CASE("A canvas needs a size") {
    REQUIRE_THROWS_AS(TileCanvas(0, 1), std::invalid_argument);
}
