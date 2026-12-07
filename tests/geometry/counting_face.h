#pragma once

#include <optional>
#include <utility>

#include "geometry/triangle.h"

// Wraps a triangle and counts how often a mesh asks it for a hit.
class CountingFace {
public:
    CountingFace(Triangle triangle, int& calls)
        : _triangle(std::move(triangle)), _calls(&calls) {}

    std::optional<Hit> hit(const Ray& ray) const {
        ++*_calls;
        return _triangle.hit(ray);
    }
    Aabb bounds() const { return _triangle.bounds(); }

private:
    Triangle _triangle;
    int* _calls;
};
