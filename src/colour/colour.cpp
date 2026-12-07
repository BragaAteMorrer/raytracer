#include "colour/colour.h"

#include <cmath>

Colour operator+(const Colour& lhs, const Colour& rhs) {
    return Colour(lhs.r() + rhs.r(), lhs.g() + rhs.g(), lhs.b() + rhs.b());
}

Colour operator*(const Colour& lhs, const Colour& rhs) {
    return Colour(lhs.r() * rhs.r(), lhs.g() * rhs.g(), lhs.b() * rhs.b());
}

Colour operator*(double factor, const Colour& colour) {
    return Colour(factor * colour.r(), factor * colour.g(), factor * colour.b());
}

Colour operator*(const Colour& colour, double factor) {
    return factor * colour;
}

bool approxEqual(const Colour& lhs, const Colour& rhs, double tolerance) {
    return std::abs(lhs.r() - rhs.r()) <= tolerance
        && std::abs(lhs.g() - rhs.g()) <= tolerance
        && std::abs(lhs.b() - rhs.b()) <= tolerance;
}
