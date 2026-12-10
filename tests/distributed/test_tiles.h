#pragma once

#include "image/image.h"

// Six pixels covering the cases the 8-bit encoding must get right.
inline Image smallTile() {
    Image tile(3, 2);
    tile.setPixel(0, 0, Colour(1, 0, 0));
    tile.setPixel(1, 0, Colour(0, 1, 0));
    tile.setPixel(2, 0, Colour(0, 0, 1));
    tile.setPixel(0, 1, Colour(0.5, 0.25, 2));     // clamped to 1
    tile.setPixel(1, 1, Colour(-1, 0.1, 0.9));     // clamped to 0
    tile.setPixel(2, 1, Colour(10.0 / 255, 1, 1)); // byte 10 is '\n'
    return tile;
}
