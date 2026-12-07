#include "render/sequential_render.h"

#include <stdexcept>
#include <utility>

#include "render/centre_sampler.h"

SequentialRender::SequentialRender() : SequentialRender(std::make_shared<CentreSampler>()) {}

SequentialRender::SequentialRender(std::shared_ptr<const Sampler> sampler)
    : _sampler(std::move(sampler)) {
    if (!_sampler) {
        throw std::invalid_argument("A render needs a sampler");
    }
}

Image SequentialRender::render(const Camera& camera, const RayTracer& tracer, int width,
                               int height) const {
    const std::vector<SamplePoint> points = _sampler->points();
    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            image.setPixel(column, row,
                           samplePixel(points, camera, tracer, column, row, width, height));
        }
    }
    return image;
}
