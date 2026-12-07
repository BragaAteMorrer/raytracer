#pragma once

#include "colour/colour.h"
#include "geometry/ray.h"

// Colour seen along a ray that hits nothing in the scene.
class Background {
public:
    virtual ~Background() = default;
    virtual Colour colour(const Ray& ray) const = 0;
};
