#include <catch2/catch_test_macros.hpp>
#include "image/image.h"

TEST_CASE("Image dimensions and pixel storage") {
    Image image(5, 4);

    CHECK(image.width() == 5);
    CHECK(image.height() == 4);

    image.setPixel(3, 2, Colour(1, 0, 0));

    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const Colour pixel = image.pixel(x, y);

            CHECK(pixel.r() == ((x == 3 && y == 2) ? 1.0 : 0.0));
            CHECK(pixel.g() == 0.0);
            CHECK(pixel.b() == 0.0);
        }
    }
}

TEST_CASE("Image rejects invalid dimensions and coordinates") {
    CHECK_THROWS(Image(0, 4));
    CHECK_THROWS(Image(5, 0));

    Image image(5, 4);

    CHECK_THROWS(image.pixel(-1, 0));
    CHECK_THROWS(image.pixel(5, 0));
    CHECK_THROWS(image.pixel(0, 4));
    CHECK_THROWS(image.setPixel(5, 0, Colour(1, 0, 0)));
}
