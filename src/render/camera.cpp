#include "render/camera.h"

#include <cmath>
#include <stdexcept>

#include "render/trace.h"

Camera::Camera(const Vector& eye, const Vector& screenCentre, double screenWidth)
    : _eye(eye), _screenCentre(screenCentre), _screenWidth(screenWidth) {
    if (!std::isfinite(screenWidth) || screenWidth <= 0.0) {
        throw std::invalid_argument("Screen width must be positive and finite");
    }
}

Ray Camera::rayThroughPixel(int column, int row, int width, int height) const {
    if (column < 0 || column >= width || row < 0 || row >= height) {
        throw std::out_of_range("Pixel is outside the camera grid");
    }
    const double pitch = _screenWidth / width;
    const double x = (column + 0.5 - width / 2.0) * pitch;
    const double y = (height / 2.0 - row - 0.5) * pitch;
    const Vector pixel = _screenCentre + Vector(x, y, 0);
    return Ray(_eye, pixel - _eye);
}

Image Camera::render(const Scene& scene, int width, int height) const {
    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            image.setPixel(column, row, trace(rayThroughPixel(column, row, width, height), scene));
        }
    }
    return image;
}
