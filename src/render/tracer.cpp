#include "render/tracer.h"

#include <stdexcept>

#include "geometry/hit.h"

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

// Nothing casts shadows yet: shadow rays arrive in plan step 8.
bool Tracer::occluded(const Vector&, const Vector&) const {
    return false;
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
