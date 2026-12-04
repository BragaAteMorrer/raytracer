#include <catch2/catch_test_macros.hpp>
#include <cstdio>
#include <jpeglib.h>
#include <filesystem>
#include <vector>
#include "output/jpeg_saver.h"

TEST_CASE("JPEG output can be decoded with expected dimensions and approximate RGB") {
    Image image(16, 16);
    for (int y=0;y<16;++y) for(int x=0;x<16;++x) image.setPixel(x,y,Colour(1,0,0));
    JpegSaver(95).save(image,"jpeg-roundtrip.jpg");
    FILE* file = std::fopen("jpeg-roundtrip.jpg","rb");
    REQUIRE(file != nullptr);
    jpeg_decompress_struct decoder{};
    jpeg_error_mgr error{};
    decoder.err = jpeg_std_error(&error);
    jpeg_create_decompress(&decoder);
    jpeg_stdio_src(&decoder,file);
    REQUIRE(jpeg_read_header(&decoder,TRUE) == JPEG_HEADER_OK);
    decoder.out_color_space=JCS_RGB;
    jpeg_start_decompress(&decoder);
    CHECK(decoder.output_width==16); CHECK(decoder.output_height==16);
    std::vector<unsigned char> pixels(decoder.output_width*3);
    while (decoder.output_scanline<decoder.output_height) {
        JSAMPROW row=pixels.data(); jpeg_read_scanlines(&decoder,&row,1);
        CHECK(pixels[0]>=245); CHECK(pixels[1]<=10); CHECK(pixels[2]<=10);
    }
    jpeg_finish_decompress(&decoder); jpeg_destroy_decompress(&decoder); std::fclose(file);
    std::filesystem::remove("jpeg-roundtrip.jpg");
    CHECK_THROWS(JpegSaver(0));
}
