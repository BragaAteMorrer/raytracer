#include "render/sampler.h"

#include <stdexcept>

Colour samplePixel(const std::vector<SamplePoint>& points, const Camera& camera,
                   const RayTracer& tracer, int column, int row, int width, int height) {
    if (points.empty()) {
        throw std::invalid_argument("A pixel needs at least one sample point");
    }
    const auto traceAt = [&](const SamplePoint& point) {
        return tracer.trace(
            camera.rayThrough(column + point.x, row + point.y, width, height), 0);
    };
    Colour sum = traceAt(points.front());
    for (std::size_t i = 1; i < points.size(); ++i) {
        sum = sum + traceAt(points[i]);
    }
    return (1.0 / static_cast<double>(points.size())) * sum;
}
