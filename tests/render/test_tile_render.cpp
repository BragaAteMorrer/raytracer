#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "background/solid_background.h"
#include "render/grid_sampler.h"
#include "render/sequential_render.h"
#include "render/tile_render.h"
#include "render/tracer.h"
#include "render/test_scenes.h"

namespace {
const Camera camera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), Vector(0, 1, 0), 50);
}

TEST_CASE("A tile holds the same pixels as that part of the full render") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Tracer tracer(scene, sky);
    const GridSampler sampler(2);
    const Image full =
        SequentialRender(std::make_shared<GridSampler>(2)).render(camera, tracer, 40, 30);

    for (const int threads : {1, 3}) {
        CAPTURE(threads);
        const Tile tile{7, 11, 13, 9};
        const Image part = renderTile(camera, tracer, sampler, 40, 30, tile, threads);
        REQUIRE(part.width() == 13);
        REQUIRE(part.height() == 9);
        for (int row = 0; row < tile.height; ++row) {
            for (int column = 0; column < tile.width; ++column) {
                const Colour a = part.pixel(column, row);
                const Colour e = full.pixel(tile.x + column, tile.y + row);
                REQUIRE((a.r() == e.r() && a.g() == e.g() && a.b() == e.b()));
            }
        }
    }
}

TEST_CASE("A tile outside the image or empty is refused") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0, 0, 0));
    const Tracer tracer(scene, sky);
    const GridSampler sampler(1);
    REQUIRE_THROWS_AS(renderTile(camera, tracer, sampler, 10, 10, Tile{5, 5, 6, 1}, 1),
                      std::invalid_argument);
    REQUIRE_THROWS_AS(renderTile(camera, tracer, sampler, 10, 10, Tile{0, 0, 0, 1}, 1),
                      std::invalid_argument);
    REQUIRE_THROWS_AS(renderTile(camera, tracer, sampler, 10, 10, Tile{-1, 0, 2, 2}, 1),
                      std::invalid_argument);
    REQUIRE_THROWS_AS(renderTile(camera, tracer, sampler, 10, 10, Tile{0, 0, 2, 2}, 0),
                      std::invalid_argument);
}
