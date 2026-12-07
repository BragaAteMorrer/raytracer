#include "background/solid_background.h"

#include <cmath>
#include <stdexcept>

SolidBackground::SolidBackground(const Colour& colour)
    : _colour(colour) {
    for (const double channel : {colour.r(), colour.g(), colour.b()}) {
        if (!std::isfinite(channel) || channel < 0.0) {
            throw std::invalid_argument("Background colour must be finite and not negative");
        }
    }
}

Colour SolidBackground::colour(const Ray&) const {
    return _colour;
}
