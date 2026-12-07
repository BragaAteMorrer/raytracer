#pragma once

#include <optional>

#include "geometry/hit.h"
#include "geometry/ray.h"

class Shape {
public:
    virtual ~Shape() = default;

    // Return the nearest hit with t > 0, a unit surface normal
    // and the ray's direction as the incoming vector.
    virtual std::optional<Hit> hit(const Ray& ray) const = 0;
};
