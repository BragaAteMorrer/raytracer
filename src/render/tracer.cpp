#include "render/tracer.h"

#include "geometry/hit.h"

Tracer::Tracer(const Scene& scene, int depth)
    : _scene(scene), _lights{scene.light()}, _depth(depth) {}

const std::vector<Light>& Tracer::lights() const {
    return _lights;
}

// No ambient term yet: added with ambient lighting (plan step 7).
Colour Tracer::ambient() const {
    return Colour(0, 0, 0);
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
