#include "render/camera.h"

#include <cmath>
#include <numbers>
#include <stdexcept>

namespace {
Vector viewDirection(const Vector& eye, const Vector& lookAt) {
    const Vector view = lookAt - eye;
    if (view.length() == 0.0) {
        throw std::invalid_argument("Camera eye and look-at point must differ");
    }
    return view.normalised();
}

// right = up x forward; zero when up is zero or along the view direction.
Vector rightAxis(const Vector& up, const Vector& forward) {
    const Vector side = up.cross(forward);
    if (!(side.length() > 1e-12 * up.length())) {
        throw std::invalid_argument("Camera up must not be zero or along the view direction");
    }
    return side.normalised();
}

double halfHeight(double verticalFovDegrees) {
    if (!(verticalFovDegrees > 0.0 && verticalFovDegrees < 180.0)) {
        throw std::invalid_argument("Camera field of view must be between 0 and 180 degrees");
    }
    return std::tan(verticalFovDegrees * std::numbers::pi / 360.0);
}
}

Camera::Camera(const Vector& eye, const Vector& lookAt, const Vector& up, double verticalFovDegrees)
    : _eye(eye),
      _forward(viewDirection(eye, lookAt)),
      _right(rightAxis(up, _forward)),
      _up(_forward.cross(_right)),
      _halfHeight(halfHeight(verticalFovDegrees)) {}

Ray Camera::rayThroughPixel(int column, int row, int width, int height) const {
    if (column < 0 || column >= width || row < 0 || row >= height) {
        throw std::out_of_range("Pixel is outside the camera grid");
    }
    return rayThrough(column + 0.5, row + 0.5, width, height);
}

Ray Camera::rayThrough(double x, double y, int width, int height) const {
    if (!(x >= 0 && x <= width && y >= 0 && y <= height)) {
        throw std::out_of_range("Point is outside the image");
    }
    // Square pixels on the image plane one unit in front of the eye.
    const double pitch = 2.0 * _halfHeight / height;
    const double across = (x - width / 2.0) * pitch;
    const double upward = (height / 2.0 - y) * pitch;
    return Ray(_eye, _forward + across * _right + upward * _up);
}
