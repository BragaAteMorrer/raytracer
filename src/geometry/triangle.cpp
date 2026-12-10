#include <stdexcept>
#include "geometry/triangle.h"
#include <cmath>

Triangle::Triangle(const Vector& a, const Vector& b, const Vector& c, const MaterialPtr& material)
    : _a(a), _edge1(b-a), _edge2(c-a),
      _normal(_edge1.cross(_edge2).normalised()), _material(material) {
    if (!_material) {
        throw std::invalid_argument("Shape requires a material");
    }
}

std::optional<Hit> Triangle::hit(const Ray& ray) const {
    // Moller–Trumbore: solve for ray parameter t and barycentric coordinates u,v.
    const Vector direction = ray.direction();
    const Vector p = direction.cross(_edge2);
    const double det = _edge1.dot(p);
    const double scale = _edge1.length() * _edge2.length() * direction.length();
    if (!std::isfinite(det) || scale == 0 || std::abs(det) <= 1e-12 * scale)
        return std::nullopt;
    const Vector offset = ray.origin() - _a;
    const double u = offset.dot(p) / det;
    if (u < 0 || u > 1) return std::nullopt;
    const Vector q = offset.cross(_edge1);
    const double v = direction.dot(q) / det;
    if (v < 0 || u + v > 1) return std::nullopt;
    const double t = _edge2.dot(q) / det;
    if (!std::isfinite(t) || t <= ray.minT()) return std::nullopt;
    return Hit{t, ray.at(t), _normal, _material, direction};
}

Aabb Triangle::bounds() const {
    const Vector b = _a + _edge1;
    const Vector c = _a + _edge2;
    return Aabb(componentMin(_a, componentMin(b, c)), componentMax(_a, componentMax(b, c)));
}

Triangle Triangle::transformed(const Transform& transform) const {
    return Triangle(transform.apply(_a), transform.apply(_a + _edge1),
                    transform.apply(_a + _edge2), _material);
}

std::array<Vector, 3> Triangle::vertices() const {
    return {_a, _a + _edge1, _a + _edge2};
}
