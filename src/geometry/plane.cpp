#include "geometry/plane.h"

#include <cmath>
#include <stdexcept>

Plane::Plane(const Vector& point, const Vector& normal, const MaterialPtr& material)
    : _point(point), _normal(normal), _material(material) {
    if (!_material) {
        throw std::invalid_argument("Shape requires a material");
    }

    const double length = normal.length();
    if (!std::isfinite(length) || length == 0.0) {
        throw std::invalid_argument("Plane normal must have positive finite length");
    }
    _normal = (1.0 / length) * normal;
}

std::optional<Hit> Plane::hit(const Ray& ray) const {
    const double denominator = _normal.dot(ray.direction());
    if (denominator == 0.0) {
        return std::nullopt;
    }
    const double t = _normal.dot(_point - ray.origin()) / denominator;
    if (!std::isfinite(t) || t <= ray.minT()) {
        return std::nullopt;
    }
    return Hit{t, ray.at(t), _normal, _material, ray.direction()};
}
