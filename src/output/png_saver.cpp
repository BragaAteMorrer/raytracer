#include "output/png_saver.h"
#include <png.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {
unsigned char byte(double v) {
    if (!std::isfinite(v)) throw std::runtime_error("Non-finite RGB channel");
    return static_cast<unsigned char>(std::lround(255 * std::clamp(v, 0.0, 1.0)));
}
}
void PngSaver::save(const Image& image, const std::string& path) const {
    std::vector<unsigned char> data;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const Colour c = image.pixel(x, y);
            data.insert(data.end(), {byte(c.r()), byte(c.g()), byte(c.b())});
        }
    }
    png_image out{};
    out.version = PNG_IMAGE_VERSION;
    out.width = image.width();
    out.height = image.height();
    out.format = PNG_FORMAT_RGB;
    if (!png_image_write_to_file(&out, path.c_str(), 0, data.data(), 0, nullptr)) {
        const std::string message = out.message;
        png_image_free(&out);
        throw std::runtime_error("PNG: " + message);
    }
    png_image_free(&out);
}
