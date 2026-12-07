#pragma once

#include <utility>
#include <vector>

#include "render/shading_context.h"

// Test double: every light is visible, ambient and traced colours are fixed.
class FakeShadingContext final : public ShadingContext {
public:
    explicit FakeShadingContext(std::vector<Light> lights,
                                const Colour& ambient = Colour(0, 0, 0),
                                const Colour& traced = Colour(0, 0, 0),
                                int depth = 0)
        : _lights(std::move(lights)), _ambient(ambient), _traced(traced), _depth(depth) {}

    explicit FakeShadingContext(const Light& light)
        : FakeShadingContext(std::vector<Light>{light}) {}

    const std::vector<Light>& lights() const override { return _lights; }
    Colour ambient() const override { return _ambient; }
    bool occluded(const Vector&, const Vector&) const override { return false; }
    Colour trace(const Ray&, int) const override { return _traced; }
    int depth() const override { return _depth; }

private:
    std::vector<Light> _lights;
    Colour _ambient;
    Colour _traced;
    int _depth;
};
