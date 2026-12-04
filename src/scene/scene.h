#pragma once

#include <memory>
#include <vector>

#include "geometry/shape.h"

class Scene {
public:
    explicit Scene(const Vector& toLight);
    Vector toLight() const { return _toLight; }
    void add(std::unique_ptr<Shape> shape);
    std::optional<Hit> nearestHit(const Ray& ray) const;

private:
    Vector _toLight;
    std::vector<std::unique_ptr<Shape>> _shapes;
};
