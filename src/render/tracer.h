#pragma once

#include <vector>

#include "background/background.h"
#include "render/shading_context.h"
#include "scene/scene.h"

// Follows rays through a scene and gives materials a ShadingContext.
// Holds references: the scene and background must outlive the tracer.
class Tracer final : public ShadingContext {
public:
    static constexpr int defaultMaxDepth = 5;

    Tracer(const Scene& scene, const Background& background, int maxDepth = defaultMaxDepth);
    Tracer(Scene&&, const Background&, int = defaultMaxDepth) = delete;
    Tracer(const Scene&, Background&&, int = defaultMaxDepth) = delete;

    const std::vector<Light>& lights() const override;
    Colour ambient() const override;
    bool occluded(const Vector& from, const Vector& to) const override;
    bool occludedDirection(const Vector& from, const Vector& direction) const override;
    // Rays deeper than the maximum depth contribute black, which ends recursion.
    Colour trace(const Ray& ray, int depth) const override;
    int depth() const override;
    bool canTraceDeeper() const override;

private:
    Tracer(const Scene& scene, const Background& background, int maxDepth, int depth);

    const Scene& _scene;
    const Background& _background;
    int _maxDepth;
    int _depth;
};
