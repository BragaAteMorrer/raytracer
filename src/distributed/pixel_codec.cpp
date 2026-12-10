#include "distributed/pixel_codec.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

unsigned char toByte(double channel) {
    if (!std::isfinite(channel)) {
        throw std::invalid_argument("Non-finite RGB channel");
    }
    return static_cast<unsigned char>(std::lround(255 * std::clamp(channel, 0.0, 1.0)));
}

std::vector<unsigned char> toRgb8(const Image& image) {
    std::vector<unsigned char> bytes;
    bytes.reserve(static_cast<std::size_t>(image.width()) * image.height() * 3);
    for (int row = 0; row < image.height(); ++row) {
        for (int column = 0; column < image.width(); ++column) {
            const Colour colour = image.pixel(column, row);
            bytes.push_back(toByte(colour.r()));
            bytes.push_back(toByte(colour.g()));
            bytes.push_back(toByte(colour.b()));
        }
    }
    return bytes;
}

Image fromRgb8(const std::vector<unsigned char>& pixels, int width, int height) {
    if (width < 1 || height < 1 ||
        pixels.size() != static_cast<std::size_t>(width) * height * 3) {
        throw std::invalid_argument("The pixels do not fill the image");
    }
    Image image(width, height);
    std::size_t i = 0;
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column, i += 3) {
            image.setPixel(column, row,
                           Colour(pixels[i] / 255.0, pixels[i + 1] / 255.0, pixels[i + 2] / 255.0));
        }
    }
    return image;
}
