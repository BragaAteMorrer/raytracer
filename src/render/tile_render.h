#pragma once

#include "image/image.h"
#include "render/camera.h"
#include "render/ray_tracer.h"
#include "render/sampler.h"

// A rectangle of a larger image: columns [x, x + width), rows [y, y + height).
struct Tile {
    int x;
    int y;
    int width;
    int height;
};

// Renders only the pixels of tile, as they would be in the full image of
// imageWidth x imageHeight: pixel (c, r) of the result is pixel
// (tile.x + c, tile.y + r) of the full render. Rows are shared among threads.
// Throws std::invalid_argument if the tile is empty or outside the image, or
// threads is less than 1.
Image renderTile(const Camera& camera, const RayTracer& tracer, const Sampler& sampler,
                 int imageWidth, int imageHeight, const Tile& tile, int threads);
