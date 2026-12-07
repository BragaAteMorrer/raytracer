#include "scene/scene.h"

#include <cmath>
#include <stdexcept>
#include <utility>

Scene::Scene(const Light& light)
    : _lights{light} {}

void Scene::add(std::unique_ptr<Shape> shape) {
    if (!shape) {
        throw std::invalid_argument("Scene requires a shape");
    }
    _shapes.push_back(std::move(shape));
}

void Scene::addLight(const Light& light) {
    _lights.push_back(light);
}

void Scene::setAmbient(const Colour& ambient) {
    for (const double channel : {ambient.r(), ambient.g(), ambient.b()}) {
        if (!std::isfinite(channel) || channel < 0.0) {
            throw std::invalid_argument("Ambient light must be finite and not negative");
        }
    }
    _ambient = ambient;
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
