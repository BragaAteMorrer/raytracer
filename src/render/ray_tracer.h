#pragma once

#include "colour/colour.h"
#include "geometry/ray.h"

// The one thing a camera needs: the colour seen along a ray.
class RayTracer {
public:
    virtual ~RayTracer() = default;
    // Primary rays are depth 0; secondary rays (e.g. reflections) go deeper.
    virtual Colour trace(const Ray& ray, int depth) const = 0;
};
