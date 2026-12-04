#pragma once

#include "geometry/shape.h"

class Sphere final : public Shape {
public:
    Sphere(const Vector& centre, double radius, const MaterialPtr& material);
    std::optional<Hit> hit(const Ray& ray) const override;

private:
    Vector _centre;
    double _radius;
    MaterialPtr _material;
};
