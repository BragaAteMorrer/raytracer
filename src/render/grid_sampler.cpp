#include "render/grid_sampler.h"

#include <stdexcept>

GridSampler::GridSampler(int n) : _n(n) {
    if (n < 1) {
        throw std::invalid_argument("A grid sampler needs at least one sample per side");
    }
}

std::vector<SamplePoint> GridSampler::points() const {
    std::vector<SamplePoint> points;
    points.reserve(static_cast<std::size_t>(_n) * _n);
    for (int j = 0; j < _n; ++j) {
        for (int i = 0; i < _n; ++i) {
            points.push_back({(i + 0.5) / _n, (j + 0.5) / _n});
        }
    }
    return points;
}
