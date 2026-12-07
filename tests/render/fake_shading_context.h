#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "render/shading_context.h"

// Test double: ambient and traced colours are fixed; lights are visible unless blocked.
class FakeShadingContext final : public ShadingContext {
public:
    explicit FakeShadingContext(std::vector<Light> lights,
                                const Colour& ambient = Colour(0, 0, 0),
                                const Colour& traced = Colour(0, 0, 0),
                                int depth = 0,
                                int maxDepth = 5)
        : _lights(std::move(lights)), _ambient(ambient), _traced(traced),
          _depth(depth), _maxDepth(maxDepth) {}

    explicit FakeShadingContext(const Light& light)
        : FakeShadingContext(std::vector<Light>{light}) {}

    // Report the light at this position as hidden from every point.
    void block(const Vector& lightPosition) { _blocked.push_back(lightPosition); }

    // Where the most recent shadow query started.
    std::optional<Vector> lastShadowOrigin() const { return _lastShadowOrigin; }

    // The most recent secondary ray, and the depth it was traced at.
    std::optional<Ray> lastTracedRay() const { return _lastTracedRay; }
    std::optional<int> lastTracedDepth() const { return _lastTracedDepth; }

    const std::vector<Light>& lights() const override { return _lights; }
    Colour ambient() const override { return _ambient; }
    bool occluded(const Vector& from, const Vector& to) const override {
        _lastShadowOrigin = from;
        for (const Vector& blocked : _blocked) {
            if ((blocked - to).length() == 0.0) {
                return true;
            }
        }
        return false;
    }
    Colour trace(const Ray& ray, int depth) const override {
        _lastTracedRay = ray;
        _lastTracedDepth = depth;
        return _traced;
    }
    int depth() const override { return _depth; }
    bool canTraceDeeper() const override { return _depth < _maxDepth; }

private:
    std::vector<Light> _lights;
    Colour _ambient;
    Colour _traced;
    int _depth;
    int _maxDepth;
    std::vector<Vector> _blocked;
    mutable std::optional<Vector> _lastShadowOrigin;
    mutable std::optional<Ray> _lastTracedRay;
    mutable std::optional<int> _lastTracedDepth;
};
