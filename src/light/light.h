#pragma once

#include "math/vector.h"
#include "colour/colour.h"

class Light {
public:
    Light(const Vector& position, const Colour& colour);

    Vector position() const;
    Colour colour() const;

private:
    Vector _position;
    Colour _colour;
};
