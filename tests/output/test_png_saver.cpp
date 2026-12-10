#include <catch2/catch_test_macros.hpp>
#include <png.h>
#include <filesystem>
#include <vector>
#include "output/png_saver.h"

TEST_CASE("PNG round trip preserves RGB and dimensions") {
    const std::string path = "png-roundtrip.png";
    Image image(3, 1);
    image.setPixel(0, 0, Colour(1, 0, 0));
    image.setPixel(1, 0, Colour(0, 1, 0));
    image.setPixel(2, 0, Colour(0.5, 0.25, 0.75));
    PngSaver().save(image, path);
    png_image decoded{};
    decoded.version = PNG_IMAGE_VERSION;
    REQUIRE(png_image_begin_read_from_file(&decoded, path.c_str()));
    CHECK(decoded.width == 3);
    CHECK(decoded.height == 1);
    decoded.format = PNG_FORMAT_RGB;
    std::vector<unsigned char> bytes(PNG_IMAGE_SIZE(decoded));
    REQUIRE(png_image_finish_read(&decoded, nullptr, bytes.data(), 0, nullptr));
    CHECK(bytes == std::vector<unsigned char>{255, 0, 0, 0, 255, 0, 127, 63, 191});
    png_image_free(&decoded);
    std::filesystem::remove(path);
}
