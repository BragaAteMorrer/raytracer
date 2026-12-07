#pragma once

#include <vector>

#include "colour/colour.h"
#include "render/camera.h"
#include "render/ray_tracer.h"

// A point inside a pixel: (0, 0) is its top-left corner, (1, 1) its bottom-right.
struct SamplePoint {
    double x;
    double y;
};

// Where rays go inside each pixel. More points smooth edges (anti-aliasing)
// at the cost of one traced ray per point.
class Sampler {
public:
    virtual ~Sampler() = default;
    // At least one point, each strictly inside the pixel.
    virtual std::vector<SamplePoint> points() const = 0;
};

// The pixel's colour: the average of the tracer's colour along the camera's
// ray through each point. One point gives that ray's colour unchanged.
Colour samplePixel(const std::vector<SamplePoint>& points, const Camera& camera,
                   const RayTracer& tracer, int column, int row, int width, int height);
