#include "render/tracer.h"

#include "geometry/hit.h"

Tracer::Tracer(const Scene& scene, int depth)
    : _scene(scene), _depth(depth) {}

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
    const auto hit = _scene.nearestHit(ray);
    if (!hit) {
        return Colour(0, 0, 0);
    }
    return hit->material->shade(*hit, Tracer(_scene, depth));
}

int Tracer::depth() const {
    return _depth;
}
