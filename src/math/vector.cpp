#include "math/vector.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Vector::Vector(double x, double y, double z) : _x(x), _y(y), _z(z) {}
double Vector::x() const { return _x; }
double Vector::y() const { return _y; }
double Vector::z() const { return _z; }
Vector Vector::operator+(const Vector& rhs) const {
    return {_x + rhs._x, _y + rhs._y, _z + rhs._z};
}
Vector Vector::operator-(const Vector& rhs) const {
    return {_x - rhs._x, _y - rhs._y, _z - rhs._z};
}
double Vector::dot(const Vector& rhs) const {
    return _x * rhs._x + _y * rhs._y + _z * rhs._z;
}
double Vector::length() const { return std::hypot(_x, _y, _z); }
Vector Vector::normalised() const {
    const double n = length();
    if (!std::isfinite(n) || n == 0) throw std::invalid_argument("Cannot normalise a zero or non-finite vector");
    return {_x / n, _y / n, _z / n};
}
Vector operator*(double scalar, const Vector& v) {
    return {scalar * v.x(), scalar * v.y(), scalar * v.z()};
}
Vector operator*(const Vector& v, double scalar) { return scalar * v; }

Vector Vector::cross(const Vector& rhs) const {
    return {_y * rhs._z - _z * rhs._y,
            _z * rhs._x - _x * rhs._z,
            _x * rhs._y - _y * rhs._x};
}

Vector Vector::operator-() const { return {-_x, -_y, -_z}; }

Vector Vector::reflect(const Vector& normal) const {
    return *this - 2.0 * dot(normal) * normal;
}

Vector componentMin(const Vector& a, const Vector& b) {
    return {std::min(a.x(), b.x()), std::min(a.y(), b.y()), std::min(a.z(), b.z())};
}

Vector componentMax(const Vector& a, const Vector& b) {
    return {std::max(a.x(), b.x()), std::max(a.y(), b.y()), std::max(a.z(), b.z())};
}
