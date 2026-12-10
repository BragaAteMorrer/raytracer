#include "distributed/tile_canvas.h"

#include <stdexcept>

namespace {
Image blank(int width, int height) {
    if (width < 1 || height < 1) {
        throw std::invalid_argument("A canvas must be at least 1 x 1");
    }
    return Image(width, height);
}
}

TileCanvas::TileCanvas(int width, int height) : _image(blank(width, height)) {}

void TileCanvas::paint(int x, int y, const Image& tile) {
    if (x < 0 || y < 0 || x + tile.width() > _image.width() ||
        y + tile.height() > _image.height()) {
        throw std::invalid_argument("The tile does not fit on the canvas");
    }
    for (int row = 0; row < tile.height(); ++row) {
        for (int column = 0; column < tile.width(); ++column) {
            _image.setPixel(x + column, y + row, tile.pixel(column, row));
        }
    }
}
