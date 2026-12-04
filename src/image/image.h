#pragma once

#include <cstddef>
#include <vector>

#include "colour/colour.h"

class Image {
public:
    Image(int width, int height);
    int width() const { return _width; }
    int height() const { return _height; }
    Colour pixel(int column, int row) const;
    void setPixel(int column, int row, const Colour& colour);

private:
    std::size_t index(int column, int row) const;

    int _width;
    int _height;
    std::vector<Colour> _pixels;
};
