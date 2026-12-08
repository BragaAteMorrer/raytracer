#pragma once
#include "math/vector.h"
#include "colour/colour.h"

class Light {
public:
    Light(const Vector& position, const Colour& colour);
    static Light directional(const Vector& travelDirection, const Colour& colour);
    Vector position() const;
    Colour colour() const;
    bool isDirectional() const { return _directional; }
    Vector towards(const Vector& point) const;
private:
    Vector _position;
    Colour _colour;
    bool _directional = false;
    Vector _travelDirection{0, 0, 0};
};
