#pragma once

#include "render/sampler.h"

// n x n rays per pixel, through the centres of an even grid of cells, row by
// row from the top-left. GridSampler(1) is the same as CentreSampler.
class GridSampler final : public Sampler {
public:
    // Throws std::invalid_argument if n is less than 1.
    explicit GridSampler(int n);

    int n() const { return _n; }
    std::vector<SamplePoint> points() const override;

private:
    int _n;
};
