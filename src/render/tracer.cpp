#include "render/tracer.h"

#include <cmath>
#include <stdexcept>

#include "geometry/hit.h"
#include "geometry/surface_offset.h"

Tracer::Tracer(const Scene& scene, const Background& background, int maxDepth)
    : Tracer(scene, background, maxDepth, 0) {}

Tracer::Tracer(const Scene& scene, const Background& background, int maxDepth, int depth)
    : _scene(scene), _background(background), _maxDepth(maxDepth), _depth(depth) {
    if (maxDepth < 0) {
        throw std::invalid_argument("Maximum trace depth must not be negative");
    }
}

const std::vector<Light>& Tracer::lights() const {
    return _scene.lights();
}

Colour Tracer::ambient() const {
    return _scene.ambient();
}

bool Tracer::occluded(const Vector& from, const Vector& to) const {
    const Vector offset = to - from;
    const double distance = offset.length();
    if (!std::isfinite(distance) || distance <= surfaceEpsilon) {
        return false;
    }
    const auto blocker = _scene.nearestHit(Ray(from, (1.0 / distance) * offset));
    return blocker && blocker->t > surfaceEpsilon && blocker->t < distance;
}

bool Tracer::occludedDirection(const Vector& from, const Vector& direction) const {
    const auto blocker = _scene.nearestHit(Ray(from, direction.normalised(), 1e-4));
    return blocker.has_value();
}

Colour Tracer::trace(const Ray& ray, int depth) const {
    if (depth > _maxDepth) {
        return Colour(0, 0, 0);
    }
    const auto hit = _scene.nearestHit(ray);
    if (!hit) {
        return _background.colour(ray);
    }
    return hit->material->shade(*hit, Tracer(_scene, _background, _maxDepth, depth));
}

int Tracer::depth() const {
    return _depth;
}

bool Tracer::canTraceDeeper() const {
    return _depth < _maxDepth;
}
