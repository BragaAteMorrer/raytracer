#include "render/tile_render.h"

#include <algorithm>
#include <exception>
#include <stdexcept>
#include <thread>
#include <vector>

Image renderTile(const Camera& camera, const RayTracer& tracer, const Sampler& sampler,
                 int imageWidth, int imageHeight, const Tile& tile, int threads) {
    if (tile.width < 1 || tile.height < 1 || tile.x < 0 || tile.y < 0 ||
        tile.x + tile.width > imageWidth || tile.y + tile.height > imageHeight) {
        throw std::invalid_argument("The tile must be a non-empty part of the image");
    }
    if (threads < 1) {
        throw std::invalid_argument("A tile render needs at least one thread");
    }
    const std::vector<SamplePoint> points = sampler.points();
    Image image(tile.width, tile.height);
    const int workers = std::min(threads, tile.height);
    std::vector<std::exception_ptr> errors(workers);

    const auto renderRows = [&](int worker, int firstRow, int lastRow) {
        try {
            for (int row = firstRow; row < lastRow; ++row) {
                for (int column = 0; column < tile.width; ++column) {
                    image.setPixel(column, row,
                                   samplePixel(points, camera, tracer, tile.x + column,
                                               tile.y + row, imageWidth, imageHeight));
                }
            }
        } catch (...) {
            errors[worker] = std::current_exception();
        }
    };
    {
        std::vector<std::jthread> pool;
        pool.reserve(workers);
        for (int worker = 0; worker < workers; ++worker) {
            pool.emplace_back(renderRows, worker, tile.height * worker / workers,
                              tile.height * (worker + 1) / workers);
        }
    }
    for (const std::exception_ptr& error : errors) {
        if (error) {
            std::rethrow_exception(error);
        }
    }
    return image;
}
