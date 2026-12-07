#pragma once

#include "image/image.h"
#include "render/camera.h"
#include "render/ray_tracer.h"

// How the pixels of an image are computed: one after another, on several
// threads, ... Each pixel is the tracer's colour along the camera's ray
// through it, so every strategy must give the same image.
class RenderStrategy {
public:
    virtual ~RenderStrategy() = default;
    virtual Image render(const Camera& camera, const RayTracer& tracer, int width,
                         int height) const = 0;
};
