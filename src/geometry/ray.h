#pragma once

#include "math/vector.h"

class Ray {
public:
    Ray(const Vector& origin, const Vector& direction)
        : _origin(origin), _direction(direction) {}

    Vector origin() const { return _origin; }
    Vector direction() const { return _direction; }
    Vector at(double t) const { return _origin + t * _direction; }

private:
    Vector _origin;
    Vector _direction;
};
