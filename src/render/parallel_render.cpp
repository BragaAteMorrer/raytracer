#include "render/parallel_render.h"

#include <algorithm>
#include <exception>
#include <stdexcept>
#include <thread>
#include <utility>
#include <vector>

#include "render/centre_sampler.h"

int ParallelRender::hardwareThreads() {
    return std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
}

ParallelRender::ParallelRender() : ParallelRender(hardwareThreads()) {}

ParallelRender::ParallelRender(int threads)
    : ParallelRender(threads, std::make_shared<CentreSampler>()) {}

ParallelRender::ParallelRender(int threads, std::shared_ptr<const Sampler> sampler)
    : _threads(threads), _sampler(std::move(sampler)) {
    if (threads < 1) {
        throw std::invalid_argument("A parallel render needs at least one thread");
    }
    if (!_sampler) {
        throw std::invalid_argument("A render needs a sampler");
    }
}

Image ParallelRender::render(const Camera& camera, const RayTracer& tracer, int width,
                             int height) const {
    const std::vector<SamplePoint> points = _sampler->points();
    Image image(width, height);
    const int workers = std::max(1, std::min(_threads, height));
    std::vector<std::exception_ptr> errors(workers);

    // Rows [firstRow, lastRow): each thread writes only its own pixels.
    const auto renderRows = [&](int worker, int firstRow, int lastRow) {
        try {
            for (int row = firstRow; row < lastRow; ++row) {
                for (int column = 0; column < width; ++column) {
                    image.setPixel(column, row,
                                   samplePixel(points, camera, tracer, column, row, width, height));
                }
            }
        } catch (...) {
            errors[worker] = std::current_exception();
        }
    };

    {
        std::vector<std::jthread> threads;
        threads.reserve(workers);
        for (int worker = 0; worker < workers; ++worker) {
            // Blocks differ by at most one row.
            const int firstRow = height * worker / workers;
            const int lastRow = height * (worker + 1) / workers;
            threads.emplace_back(renderRows, worker, firstRow, lastRow);
        }
    } // jthread joins on destruction

    for (const std::exception_ptr& error : errors) {
        if (error) {
            std::rethrow_exception(error);
        }
    }
    return image;
}
