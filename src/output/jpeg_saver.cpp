#include "output/jpeg_saver.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <csetjmp>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <vector>
#include <jpeglib.h>

namespace {
struct EncoderError {
    jpeg_error_mgr base;
    std::jmp_buf jump;
    char message[JMSG_LENGTH_MAX]{};
};
void onError(j_common_ptr info) {
    auto* error = reinterpret_cast<EncoderError*>(info->err);
    (*info->err->format_message)(info, error->message);
    std::longjmp(error->jump, 1);
}
struct Encoder {
    jpeg_compress_struct info{};
    EncoderError error{};
    unsigned char* output = nullptr;
    unsigned long size = 0;
    ~Encoder() { jpeg_destroy_compress(&info); std::free(output); }
};
unsigned char toByte(double v) {
    if (!std::isfinite(v)) throw std::runtime_error("Non-finite RGB channel");
    return static_cast<unsigned char>(std::lround(255 * std::clamp(v, 0.0, 1.0)));
}
}
JpegSaver::JpegSaver(int quality) : _quality(quality) {
    if (quality < 1 || quality > 100) throw std::invalid_argument("JPEG quality must be 1..100");
}
void JpegSaver::save(const Image& image, const std::string& path) const {
    std::vector<unsigned char> data;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const Colour c = image.pixel(x,y);
            data.insert(data.end(), {toByte(c.r()), toByte(c.g()), toByte(c.b())});
        }
    }
    // Heap-owned state stays valid across the C library's error jump.
    auto encoder = std::make_unique<Encoder>();
    auto& info = encoder->info;
    info.err = jpeg_std_error(&encoder->error.base);
    encoder->error.base.error_exit = onError;
    if (setjmp(encoder->error.jump))
        throw std::runtime_error(std::string("JPEG: ") + encoder->error.message);
    jpeg_create_compress(&info);
    jpeg_mem_dest(&info, &encoder->output, &encoder->size);
    info.image_width = image.width();
    info.image_height = image.height();
    info.input_components = 3;
    info.in_color_space = JCS_RGB;
    jpeg_set_defaults(&info);
    jpeg_set_quality(&info, _quality, TRUE);
    jpeg_start_compress(&info, TRUE);
    while (info.next_scanline < info.image_height) {
        JSAMPROW row = data.data() + static_cast<std::size_t>(info.next_scanline) * image.width() * 3;
        jpeg_write_scanlines(&info, &row, 1);
    }
    jpeg_finish_compress(&info);
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(encoder->output), static_cast<std::streamsize>(encoder->size));
    file.close();
    if (!file) throw std::runtime_error("Cannot write JPEG: " + path);
}
