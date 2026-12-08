#include "render/camera.h"
#include <cmath>
#include <stdexcept>
#include "render/trace.h"

Camera::Camera(const Vector& eye, const Vector& screenCentre, double screenWidth)
    : _eye(eye), _screenCentre(screenCentre), _screenWidth(screenWidth) {
    if (!std::isfinite(screenWidth) || screenWidth <= 0.0)
        throw std::invalid_argument("Screen width must be positive and finite");
}

Ray Camera::rayThroughPixel(int column, int row, int width, int height) const {
    if (column < 0 || column >= width || row < 0 || row >= height)
        throw std::out_of_range("Pixel is outside the camera grid");
    const double pitch = _screenWidth / width;
    const double x = (column + 0.5 - width / 2.0) * pitch;
    const double y = (height / 2.0 - row - 0.5) * pitch;
    const Vector pixel = _screenCentre + Vector(x, y, 0);
    return Ray(_eye, pixel - _eye);
}

Image Camera::render(const Scene& scene, int width, int height) const {
    return renderTile(scene, width, height, Tile{0, 0, width, height});
}

Image Camera::renderTile(const Scene& scene, int imageWidth, int imageHeight, const Tile& tile) const {
    if (imageWidth <= 0 || imageHeight <= 0 || tile.x < 0 || tile.y < 0 ||
        tile.width <= 0 || tile.height <= 0 || tile.x > imageWidth || tile.y > imageHeight ||
        tile.width > imageWidth - tile.x || tile.height > imageHeight - tile.y)
        throw std::invalid_argument("Tile is outside the image grid");
    Image image(tile.width, tile.height);
    for (int row = 0; row < tile.height; ++row)
        for (int column = 0; column < tile.width; ++column)
            image.setPixel(column, row, trace(rayThroughPixel(tile.x + column, tile.y + row,
                                                             imageWidth, imageHeight), scene));
    return image;
}
