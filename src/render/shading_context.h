#pragma once

#include <vector>

#include "colour/colour.h"
#include "geometry/ray.h"
#include "light/light.h"

// What a material may ask of the renderer while shading one hit.
// Materials depend on this abstraction, never on Scene or the tracer itself.
class ShadingContext {
public:
    virtual ~ShadingContext() = default;

    virtual const std::vector<Light>& lights() const = 0;
    virtual Colour ambient() const = 0;
    // True when something blocks the straight path from `from` to `to`.
    virtual bool occluded(const Vector& from, const Vector& to) const = 0;
    // Colour seen along a secondary ray, shaded at the given recursion depth.
    virtual Colour trace(const Ray& ray, int depth) const = 0;
    // Recursion depth of the hit being shaded; primary rays are depth 0.
    virtual int depth() const = 0;
};
