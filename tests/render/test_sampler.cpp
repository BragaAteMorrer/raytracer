#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <memory>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include "background/solid_background.h"
#include "render/centre_sampler.h"
#include "render/grid_sampler.h"
#include "render/parallel_render.h"
#include "render/sequential_render.h"
#include "render/test_scenes.h"
#include "render/tracer.h"

namespace {
const Camera sceneCamera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), Vector(0, 1, 0), 50);
// Looks along +Z with no roll: image right is +X, image up is +Y.
const Camera straightCamera(Vector(0, 0, 0), Vector(0, 0, 1), Vector(0, 1, 0), 40);

// White on the right half of the view (x > 0), black on the left.
class VerticalEdge final : public RayTracer {
public:
    Colour trace(const Ray& ray, int) const override {
        return ray.direction().x() > 0 ? Colour(1, 1, 1) : Colour(0, 0, 0);
    }
};

// White only in the upper-right quarter of the view.
class Corner final : public RayTracer {
public:
    Colour trace(const Ray& ray, int) const override {
        const Vector d = ray.direction();
        return d.x() > 0 && d.y() > 0 ? Colour(1, 1, 1) : Colour(0, 0, 0);
    }
};

std::shared_ptr<const Sampler> grid(int n) { return std::make_shared<GridSampler>(n); }
}

TEST_CASE("A ray through a pixel's centre point is the pixel's ray") {
    for (const auto& [column, row] : {std::pair{0, 0}, std::pair{6, 2}, std::pair{3, 4}}) {
        const Ray byPixel = sceneCamera.rayThroughPixel(column, row, 7, 5);
        const Ray byPoint = sceneCamera.rayThrough(column + 0.5, row + 0.5, 7, 5);
        CHECK(byPoint.direction().x() == byPixel.direction().x());
        CHECK(byPoint.direction().y() == byPixel.direction().y());
        CHECK(byPoint.direction().z() == byPixel.direction().z());
    }
}

TEST_CASE("A ray can pass through any point of a pixel") {
    // 4 x 2 image, 40 degrees: half-height tan(20), so a pixel is tan(20) wide.
    const double pitch = std::tan(20 * std::numbers::pi / 180);
    const Vector d = straightCamera.rayThrough(1.25, 0.75, 4, 2).direction();
    CHECK(d.x() == Catch::Approx(-0.75 * pitch));
    CHECK(d.y() == Catch::Approx(0.25 * pitch));
    CHECK(d.z() == Catch::Approx(1));
    CHECK_THROWS_AS(straightCamera.rayThrough(4.5, 1, 4, 2), std::out_of_range);
    CHECK_THROWS_AS(straightCamera.rayThrough(1, -0.1, 4, 2), std::out_of_range);
}

TEST_CASE("The centre sampler samples the pixel's centre once") {
    const auto points = CentreSampler().points();
    REQUIRE(points.size() == 1);
    CHECK(points[0].x == 0.5);
    CHECK(points[0].y == 0.5);
}

TEST_CASE("A grid sampler samples the centres of n x n cells") {
    const auto two = GridSampler(2).points();
    REQUIRE(two.size() == 4);
    CHECK((two[0].x == 0.25 && two[0].y == 0.25));
    CHECK((two[1].x == 0.75 && two[1].y == 0.25));
    CHECK((two[2].x == 0.25 && two[2].y == 0.75));
    CHECK((two[3].x == 0.75 && two[3].y == 0.75));

    const auto three = GridSampler(3).points();
    REQUIRE(three.size() == 9);
    CHECK(three[4].x == Catch::Approx(0.5));
    CHECK(three[4].y == Catch::Approx(0.5));

    CHECK_THROWS_AS(GridSampler(0), std::invalid_argument);
    CHECK_THROWS_AS(GridSampler(-1), std::invalid_argument);
}

TEST_CASE("With n = 1 the image is the same as before") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Tracer tracer(scene, sky);
    const Image before = SequentialRender().render(sceneCamera, tracer, 41, 23);

    requireSameImage(SequentialRender(grid(1)).render(sceneCamera, tracer, 41, 23), before);
    requireSameImage(ParallelRender(3, grid(1)).render(sceneCamera, tracer, 41, 23), before);
}

TEST_CASE("With n = 2 a pixel on an edge is the average of its 4 samples") {
    SECTION("a vertical edge through the middle pixel: 2 of 4 samples are white") {
        const Image image = SequentialRender(grid(2)).render(straightCamera, VerticalEdge(), 3, 3);
        CHECK(image.pixel(0, 1).r() == 0);
        CHECK(image.pixel(1, 1).r() == 0.5);
        CHECK(image.pixel(2, 1).r() == 1);
        // Without anti-aliasing the same pixel is all or nothing.
        const Image sharp = SequentialRender().render(straightCamera, VerticalEdge(), 3, 3);
        CHECK(sharp.pixel(1, 1).r() == 0);
    }
    SECTION("a corner in the middle pixel: 1 of 4 samples is white") {
        const Image image = SequentialRender(grid(2)).render(straightCamera, Corner(), 3, 3);
        CHECK(image.pixel(1, 1).r() == 0.25);
        CHECK(image.pixel(2, 0).r() == 1);
        CHECK(image.pixel(2, 1).r() == 0.5);
        CHECK(image.pixel(0, 0).r() == 0);
    }
    SECTION("in a real scene every pixel averages the rays through its 4 points") {
        const Scene scene = richScene();
        const SolidBackground sky(Colour(0.44, 0.62, 0.85));
        const Tracer tracer(scene, sky);
        const Image image = SequentialRender(grid(2)).render(sceneCamera, tracer, 24, 14);
        for (int row = 0; row < 14; ++row) {
            for (int column = 0; column < 24; ++column) {
                Colour sum(0, 0, 0);
                for (const double dy : {0.25, 0.75}) {
                    for (const double dx : {0.25, 0.75}) {
                        sum = sum + tracer.trace(
                                        sceneCamera.rayThrough(column + dx, row + dy, 24, 14), 0);
                    }
                }
                REQUIRE(approxEqual(image.pixel(column, row), 0.25 * sum, 1e-12));
            }
        }
    }
}

TEST_CASE("Anti-aliased parallel and sequential images are identical") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Tracer tracer(scene, sky);
    requireSameImage(ParallelRender(4, grid(2)).render(sceneCamera, tracer, 33, 19),
                     SequentialRender(grid(2)).render(sceneCamera, tracer, 33, 19));
}

TEST_CASE("A render needs a sampler, and a pixel at least one sample") {
    CHECK_THROWS_AS(SequentialRender(nullptr), std::invalid_argument);
    CHECK_THROWS_AS(ParallelRender(2, nullptr), std::invalid_argument);
    CHECK_THROWS_AS(samplePixel({}, straightCamera, VerticalEdge(), 0, 0, 1, 1),
                    std::invalid_argument);
}
