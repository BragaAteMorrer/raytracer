#include "math/transform.h"

#include <cmath>
#include <numbers>

Transform::Transform()
    : _linear{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}, _offset(0, 0, 0) {}

Transform::Transform(const Matrix& linear, const Vector& offset)
    : _linear(linear), _offset(offset) {}

Transform Transform::scaling(const Vector& factors) {
    return {{{{factors.x(), 0, 0}, {0, factors.y(), 0}, {0, 0, factors.z()}}},
            Vector(0, 0, 0)};
}

Transform Transform::rotationY(double degrees) {
    const double radians = degrees * std::numbers::pi / 180.0;
    const double c = std::cos(radians);
    const double s = std::sin(radians);
    return {{{{c, 0, s}, {0, 1, 0}, {-s, 0, c}}}, Vector(0, 0, 0)};
}

Transform Transform::translation(const Vector& offset) {
    return {Transform()._linear, offset};
}

Transform Transform::then(const Transform& next) const {
    // next(this(p)) = N(Lp + o) + n = (NL)p + (No + n)
    Matrix product{};
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 3; ++column) {
            for (int k = 0; k < 3; ++k) {
                product[row][column] += next._linear[row][k] * _linear[k][column];
            }
        }
    }
    return {product, next.apply(_offset)};
}

Vector Transform::apply(const Vector& point) const {
    const auto rowDot = [&point](const std::array<double, 3>& row) {
        return row[0] * point.x() + row[1] * point.y() + row[2] * point.z();
    };
    return Vector(rowDot(_linear[0]), rowDot(_linear[1]), rowDot(_linear[2])) + _offset;
}
