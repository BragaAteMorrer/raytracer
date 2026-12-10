#pragma once

#include "image/image.h"

// The image being put together from tiles. Unpainted pixels are black.
class TileCanvas {
public:
    // Throws std::invalid_argument if a size is less than 1.
    TileCanvas(int width, int height);

    // Copies tile in with its top-left pixel at (x, y). Throws
    // std::invalid_argument, and changes nothing, if it does not fit.
    void paint(int x, int y, const Image& tile);

    const Image& image() const { return _image; }

private:
    Image _image;
};
