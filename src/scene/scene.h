#pragma once

#include <memory>
#include <vector>

#include "geometry/shape.h"
#include "light/light.h"

class Scene {
public:
    Scene() = default;
    explicit Scene(const Light& light);

    void add(std::unique_ptr<Shape> shape);
    void addLight(const Light& light);
    // Light reaching every surface regardless of shadows; channels must be finite and >= 0.
    void setAmbient(const Colour& ambient);

    const std::vector<Light>& lights() const { return _lights; }
    Colour ambient() const { return _ambient; }
    std::optional<Hit> nearestHit(const Ray& ray) const;

private:
    std::vector<Light> _lights;
    Colour _ambient{0, 0, 0};
    std::vector<std::unique_ptr<Shape>> _shapes;
};
