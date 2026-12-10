#pragma once

#include "math/vector.h"

class Ray {
public:
    Ray(const Vector& origin, const Vector& direction, double minT = 0.0)
        : _origin(origin), _direction(direction), _minT(minT) {}

    Vector origin() const { return _origin; }
    Vector direction() const { return _direction; }
    // Exclusive lower bound for intersections along this ray.
    double minT() const { return _minT; }
    Vector at(double t) const { return _origin + t * _direction; }

private:
    Vector _origin;
    Vector _direction;
    double _minT;
};
