#include "light/light.h"

Light::Light(const Vector& position, const Colour& colour)
    : _position(position), _colour(colour) {}

Light Light::directional(const Vector& travelDirection, const Colour& colour) {
    Light light(Vector(0, 0, 0), colour);
    light._directional = true;
    light._travelDirection = travelDirection.normalised();
    return light;
}

Vector Light::position() const { return _position; }
Colour Light::colour() const { return _colour; }

Vector Light::towards(const Vector& point) const {
    return _directional ? -1.0 * _travelDirection : _position - point;
}
