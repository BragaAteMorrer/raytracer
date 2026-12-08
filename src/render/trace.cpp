#include "render/trace.h"
#include <cmath>

namespace {
constexpr double epsilon = 1e-6;

Colour add(const Colour& a, const Colour& b) {
    return Colour(a.r() + b.r(), a.g() + b.g(), a.b() + b.b());
}

Ray secondaryRay(const Hit& hit, const Vector& direction) {
    const double side = hit.normal.dot(direction) >= 0 ? 1.0 : -1.0;
    return Ray(hit.point + (side * epsilon) * hit.normal, direction);
}

bool shadowed(const Hit& hit, const Scene& scene) {
    const Light& light = scene.light();
    const Vector towards = light.towards(hit.point);
    const double distance = towards.length();
    if (!std::isfinite(distance) || distance <= epsilon) return false;
    const Ray shifted = secondaryRay(hit, (1.0 / distance) * towards);
    const Vector offset = light.towards(shifted.origin());
    const double limit = offset.length();
    if (!std::isfinite(limit) || limit <= epsilon) return false;
    const auto blocker = scene.nearestHit(Ray(shifted.origin(), (1.0 / limit) * offset));
    return blocker && (light.isDirectional() || blocker->t < limit);
}

Colour traceDepth(const Ray& ray, const Scene& scene, unsigned remaining) {
    const auto hit = scene.nearestHit(ray);
    if (!hit) return scene.settings().background;
    const auto& material = *hit->material;
    const auto& settings = scene.settings();
    Colour local = material.shade(*hit, scene.light());
    if (material.receivesLight()) {
        const Colour ambient = material.ambient(settings.ambient);
        local = settings.shadows && shadowed(*hit, scene)
            ? ambient : add(ambient, (1.0 - settings.ambient) * local);
    }
    const double reflectivity = material.reflectivity();
    if (remaining == 0 || reflectivity == 0) return local;
    const Vector incoming = ray.direction().normalised();
    const Vector reflected = incoming - (2.0 * incoming.dot(hit->normal)) * hit->normal;
    const Colour bounce = traceDepth(secondaryRay(*hit, reflected), scene, remaining - 1);
    return add((1.0 - reflectivity) * local, reflectivity * bounce);
}
}

Colour trace(const Ray& ray, const Scene& scene) {
    return traceDepth(ray, scene, scene.settings().reflections);
}
