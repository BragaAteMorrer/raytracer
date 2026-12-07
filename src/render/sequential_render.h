#pragma once

#include "render/render_strategy.h"

// Renders every pixel on the calling thread, row by row from the top.
class SequentialRender final : public RenderStrategy {
public:
    Image render(const Camera& camera, const RayTracer& tracer, int width,
                 int height) const override;
};
