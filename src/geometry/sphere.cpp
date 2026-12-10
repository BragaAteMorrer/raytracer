#include "geometry/sphere.h"

#include <cmath>
#include <stdexcept>

Sphere::Sphere(const Vector& centre, double radius, const MaterialPtr& material)
    : _centre(centre), _radius(radius), _material(material) {
    if (!_material) {
        throw std::invalid_argument("Shape requires a material");
    }

    if (!std::isfinite(radius) || radius <= 0.0) {
        throw std::invalid_argument("Sphere radius must be positive and finite");
    }
}

std::optional<Hit> Sphere::hit(const Ray& ray) const {
    const Vector offset = ray.origin() - _centre;
    const Vector direction = ray.direction();
    const double a = direction.dot(direction);
    const double halfB = direction.dot(offset);
    const double c = offset.dot(offset) - _radius * _radius;
    const double discriminant = halfB * halfB - a * c;
    if (a == 0.0 || discriminant < 0.0) {
        return std::nullopt;
    }

    const double root = std::sqrt(discriminant);
    const double near = (-halfB - root) / a;
    const double far = (-halfB + root) / a;
    const double t = near > ray.minT() ? near : far;
    if (!std::isfinite(t) || t <= ray.minT()) {
        return std::nullopt;
    }
    const Vector point = ray.at(t);
    return Hit{t, point, (1.0 / _radius) * (point - _centre), _material, direction};
}
