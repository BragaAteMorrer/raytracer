#pragma once

#include "colour/colour.h"
#include "math/vector.h"

class Material {
public:
    explicit Material(const Colour& colour) : _colour(colour) {}
    Colour colour() const { return _colour; }

    // Both directions must be unit vectors.
    Colour shade(const Vector& normal, const Vector& toLight) const;

private:
    Colour _colour;
};
