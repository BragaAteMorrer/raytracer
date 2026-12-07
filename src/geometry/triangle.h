#pragma once
#include "geometry/aabb.h"
#include "geometry/shape.h"

class Triangle final : public Shape {
public:
    Triangle(const Vector& a, const Vector& b, const Vector& c, const MaterialPtr& material);
    std::optional<Hit> hit(const Ray& ray) const override;
    // The smallest box enclosing the three vertices.
    Aabb bounds() const;
private:
    Vector _a;
    Vector _edge1;
    Vector _edge2;
    Vector _normal;
    MaterialPtr _material;
};
