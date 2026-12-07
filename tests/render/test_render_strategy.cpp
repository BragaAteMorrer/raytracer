#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <memory>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>

#include "background/solid_background.h"
#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/lambert_shader.h"
#include "material/reflective_material.h"
#include "mesh/primitives.h"
#include "render/parallel_render.h"
#include "render/sequential_render.h"
#include "render/tracer.h"

namespace {
// Shadows, a reflective floor and a BVH mesh: every part of the tracer runs.
Scene richScene() {
    Scene scene(Light(Vector(-4, 6, -5), Colour(1, 1, 1)));
    scene.addLight(Light(Vector(5, 3, -2), Colour(0.3, 0.3, 0.5)));
    scene.setAmbient(Colour(0.05, 0.05, 0.05));
    scene.add(std::make_unique<Sphere>(
        Vector(-1.2, 1, 1), 1, std::make_shared<LambertShader>(Colour(1, 0.2, 0.2))));
    scene.add(std::make_unique<Mesh>(placeMesh(
        makeIcosphere(2, std::make_shared<LambertShader>(Colour(0.2, 0.4, 1))),
        Transform::scaling(Vector(0.8, 0.8, 0.8)).then(Transform::translation(Vector(1.3, 0.8, 0.5))))));
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 1, 0),
        std::make_shared<ReflectiveMaterial>(
            std::make_shared<LambertShader>(Colour(0.6, 0.6, 0.6)), 0.4)));
    return scene;
}

const Camera camera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), Vector(0, 1, 0), 50);

void requireSameImage(const Image& actual, const Image& expected) {
    REQUIRE(actual.width() == expected.width());
    REQUIRE(actual.height() == expected.height());
    for (int row = 0; row < expected.height(); ++row) {
        for (int column = 0; column < expected.width(); ++column) {
            const Colour a = actual.pixel(column, row);
            const Colour e = expected.pixel(column, row);
            if (a.r() != e.r() || a.g() != e.g() || a.b() != e.b()) {
                FAIL("pixel (" << column << ", " << row << ") differs");
            }
        }
    }
}
}

TEST_CASE("The parallel image equals the sequential image pixel for pixel") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Tracer tracer(scene, sky);
    const RenderStrategy& sequential = SequentialRender();

    for (const int threads : {1, 2, 3, 4, 7}) {
        CAPTURE(threads);
        const RenderStrategy& parallel = ParallelRender(threads);
        // 23 rows do not divide evenly among 2, 3, 4 or 7 threads.
        requireSameImage(parallel.render(camera, tracer, 41, 23),
                         sequential.render(camera, tracer, 41, 23));
    }
}

TEST_CASE("More threads than rows still renders every row") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Tracer tracer(scene, sky);
    requireSameImage(ParallelRender(16).render(camera, tracer, 9, 3),
                     SequentialRender().render(camera, tracer, 9, 3));
}

TEST_CASE("Parallel rendering traces each pixel once, at depth zero, on several threads") {
    class RecordingTracer final : public RayTracer {
    public:
        Colour trace(const Ray&, int depth) const override {
            ++calls;
            if (depth != 0) ++nonPrimary;
            const std::lock_guard lock(mutex); // the fake's own bookkeeping only
            threadIds.insert(std::this_thread::get_id());
            return Colour(0.5, 0.25, 0.125);
        }
        mutable std::atomic<int> calls = 0;
        mutable std::atomic<int> nonPrimary = 0;
        mutable std::mutex mutex;
        mutable std::set<std::thread::id> threadIds;
    };

    const RecordingTracer tracer;
    const Image image = ParallelRender(4).render(camera, tracer, 16, 8);
    CHECK(tracer.calls == 16 * 8);
    CHECK(tracer.nonPrimary == 0);
    CHECK(tracer.threadIds.size() == 4);
    CHECK(tracer.threadIds.count(std::this_thread::get_id()) == 0);
    CHECK(image.pixel(15, 7).g() == 0.25);
}

TEST_CASE("An error on a render thread reaches the caller") {
    class FailingTracer final : public RayTracer {
    public:
        Colour trace(const Ray& ray, int) const override {
            if (ray.direction().y() < 0) throw std::runtime_error("lower half failed");
            return Colour(0, 0, 0);
        }
    };
    CHECK_THROWS_AS(ParallelRender(4).render(camera, FailingTracer(), 8, 8), std::runtime_error);
}

TEST_CASE("A parallel render needs at least one thread") {
    CHECK(ParallelRender().threads() >= 1);
    CHECK(ParallelRender(3).threads() == 3);
    CHECK_THROWS_AS(ParallelRender(0), std::invalid_argument);
    CHECK_THROWS_AS(ParallelRender(-2), std::invalid_argument);
}
