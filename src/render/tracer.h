#pragma once

#include <vector>

#include "render/shading_context.h"
#include "scene/scene.h"

// Follows rays through a scene and gives materials a ShadingContext.
class Tracer final : public ShadingContext {
public:
    explicit Tracer(const Scene& scene, int depth = 0);

    const std::vector<Light>& lights() const override;
    Colour ambient() const override;
    bool occluded(const Vector& from, const Vector& to) const override;
    Colour trace(const Ray& ray, int depth) const override;
    int depth() const override;

private:
    const Scene& _scene;
    std::vector<Light> _lights;
    int _depth;
};
