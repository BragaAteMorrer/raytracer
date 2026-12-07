#include "render/parallel_render.h"

#include <algorithm>
#include <exception>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {
int hardwareThreads() {
    return std::max(1, static_cast<int>(std::thread::hardware_concurrency()));
}
}

ParallelRender::ParallelRender() : _threads(hardwareThreads()) {}

ParallelRender::ParallelRender(int threads) : _threads(threads) {
    if (threads < 1) {
        throw std::invalid_argument("A parallel render needs at least one thread");
    }
}

Image ParallelRender::render(const Camera& camera, const RayTracer& tracer, int width,
                             int height) const {
    Image image(width, height);
    const int workers = std::max(1, std::min(_threads, height));
    std::vector<std::exception_ptr> errors(workers);

    // Rows [firstRow, lastRow): each thread writes only its own pixels.
    const auto renderRows = [&](int worker, int firstRow, int lastRow) {
        try {
            for (int row = firstRow; row < lastRow; ++row) {
                for (int column = 0; column < width; ++column) {
                    image.setPixel(column, row,
                                   tracer.trace(camera.rayThroughPixel(column, row, width, height), 0));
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
