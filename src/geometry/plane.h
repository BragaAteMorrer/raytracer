#pragma once

#include "geometry/shape.h"

class Plane final : public Shape {
public:
    Plane(const Vector& point, const Vector& normal, const MaterialPtr& material);
    std::optional<Hit> hit(const Ray& ray) const override;

private:
    Vector _point;
    Vector _normal;
    MaterialPtr _material;
};
