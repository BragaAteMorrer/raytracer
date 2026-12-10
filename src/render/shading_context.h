#pragma once

#include <vector>
#include <stdexcept>

#include "light/light.h"
#include "render/ray_tracer.h"

// What a material may ask of the renderer while shading one hit.
// Materials depend on this abstraction, never on Scene or the tracer itself.
// trace(ray, depth), inherited from RayTracer, gives the colour seen along a secondary ray.
class ShadingContext : public RayTracer {
public:
    virtual const std::vector<Light>& lights() const = 0;
    virtual Colour ambient() const = 0;
    // True when something blocks the straight path from `from` to `to`.
    virtual bool occluded(const Vector& from, const Vector& to) const = 0;
    virtual bool occludedDirection(const Vector&, const Vector&) const {
        throw std::logic_error("directional occlusion unsupported by context");
    }
    // Recursion depth of the hit being shaded; primary rays are depth 0.
    virtual int depth() const = 0;
    // False at the maximum depth: a material must not trace further rays.
    virtual bool canTraceDeeper() const = 0;
};
