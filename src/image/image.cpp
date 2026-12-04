#include "image/image.h"

#include <limits>
#include <stdexcept>

namespace {
std::size_t pixelCount(int width, int height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Image dimensions must be positive");
    }
    const auto columns = static_cast<std::size_t>(width);
    const auto rows = static_cast<std::size_t>(height);
    if (rows > std::numeric_limits<std::size_t>::max() / columns) {
        throw std::length_error("Image dimensions are too large");
    }
    return columns * rows;
}
}

Image::Image(int width, int height)
    : _width(width), _height(height), _pixels(pixelCount(width, height), Colour(0, 0, 0)) {}

std::size_t Image::index(int column, int row) const {
    if (column < 0 || column >= _width || row < 0 || row >= _height) {
        throw std::out_of_range("Pixel is outside the image");
    }
    return static_cast<std::size_t>(row) * _width + column;
}

Colour Image::pixel(int column, int row) const {
    return _pixels[index(column, row)];
}

void Image::setPixel(int column, int row, const Colour& colour) {
    _pixels[index(column, row)] = colour;
}
