#include "scene/scene.h"

#include <cmath>
#include <stdexcept>
#include <utility>

Scene::Scene(const Vector& toLight) : _toLight(toLight) {
    const double length = toLight.length();
    if (!std::isfinite(length) || length == 0.0) {
        throw std::invalid_argument("Light direction must have positive finite length");
    }
    _toLight = (1.0 / length) * toLight;
}

void Scene::add(std::unique_ptr<Shape> shape) {
    if (!shape) {
        throw std::invalid_argument("Scene requires a shape");
    }
    _shapes.push_back(std::move(shape));
}

std::optional<Hit> Scene::nearestHit(const Ray& ray) const {
    std::optional<Hit> closest;
    for (const auto& shape : _shapes) {
        const auto hit = shape->hit(ray);
        if (hit && (!closest || hit->t < closest->t)) {
            closest = hit;
        }
    }
    return closest;
}
