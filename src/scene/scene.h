#pragma once

#include <memory>
#include <vector>

#include "geometry/shape.h"
#include "light/light.h"

class Scene {
public:
    explicit Scene(const Light& light);
    const Light& light() const { return _light; }
    void add(std::unique_ptr<Shape> shape);
    std::optional<Hit> nearestHit(const Ray& ray) const;

private:
    Light _light;
    std::vector<std::unique_ptr<Shape>> _shapes;
};
