#include "scene/scene.h"
#include <cmath>
#include <stdexcept>
#include <utility>

Scene::Scene(const Light& light, const RenderSettings& settings)
    : _light(light), _settings(settings) {
    if (!std::isfinite(settings.ambient) || settings.ambient < 0 || settings.ambient > 1)
        throw std::invalid_argument("Ambient intensity must be in [0, 1]");
    if (settings.reflections > 64)
        throw std::invalid_argument("Reflection limit exceeds local safety bound");
}

void Scene::add(std::unique_ptr<Shape> shape) {
    if (!shape) throw std::invalid_argument("Scene requires a shape");
    _shapes.push_back(std::move(shape));
}

std::optional<Hit> Scene::nearestHit(const Ray& ray) const {
    std::optional<Hit> closest;
    for (const auto& shape : _shapes) {
        const auto hit = shape->hit(ray);
        if (hit && std::isfinite(hit->t) && hit->t > 0 && (!closest || hit->t < closest->t))
            closest = hit;
    }
    return closest;
}
