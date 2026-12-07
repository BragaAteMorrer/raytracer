#pragma once

#include "render/sampler.h"

// One ray through the centre of each pixel: sharp, aliased edges.
class CentreSampler final : public Sampler {
public:
    std::vector<SamplePoint> points() const override;
};
