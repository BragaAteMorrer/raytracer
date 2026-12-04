#pragma once

#include <optional>

#include "geometry/hit.h"
#include "geometry/ray.h"

class Shape {
public:
    virtual ~Shape() = default;

    // Return the nearest hit with t > 0 and a unit surface normal.
    virtual std::optional<Hit> hit(const Ray& ray) const = 0;
};
