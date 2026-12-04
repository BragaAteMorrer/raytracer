#include "output/png_saver.h"
#include "lodepng.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {
unsigned char byte(double v) {
    if (!std::isfinite(v)) {
        throw std::runtime_error("Non-finite RGB channel");
    }

    return static_cast<unsigned char>(
        std::lround(255 * std::clamp(v, 0.0, 1.0))
    );
}
}

void PngSaver::save(
    const Image& image,
    const std::string& path
) const {
    std::vector<unsigned char> data;

    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const Colour c = image.pixel(x, y);

            data.push_back(byte(c.r()));
            data.push_back(byte(c.g()));
            data.push_back(byte(c.b()));
        }
    }

    const unsigned error = lodepng::encode(
        path,
        data,
        image.width(),
        image.height(),
        LCT_RGB,
        8
    );

    if (error != 0) {
        throw std::runtime_error(
            std::string("PNG: ") + lodepng_error_text(error)
        );
    }
}
