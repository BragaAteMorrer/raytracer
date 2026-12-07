#include "render/sequential_render.h"

Image SequentialRender::render(const Camera& camera, const RayTracer& tracer, int width,
                               int height) const {
    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            image.setPixel(column, row,
                           tracer.trace(camera.rayThroughPixel(column, row, width, height), 0));
        }
    }
    return image;
}
