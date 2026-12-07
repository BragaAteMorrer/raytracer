#pragma once

#include <memory>

#include "render/render_strategy.h"
#include "render/sampler.h"

// Renders every pixel on the calling thread, row by row from the top.
class SequentialRender final : public RenderStrategy {
public:
    // One ray through each pixel's centre.
    SequentialRender();
    // Throws std::invalid_argument if sampler is null.
    explicit SequentialRender(std::shared_ptr<const Sampler> sampler);

    Image render(const Camera& camera, const RayTracer& tracer, int width,
                 int height) const override;

private:
    std::shared_ptr<const Sampler> _sampler;
};
