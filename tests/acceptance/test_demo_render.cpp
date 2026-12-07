// Acceptance tests: render the demo scene small (96 x 54) with the same
// renderer as main.cpp and check what the picture shows.
#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <cmath>
#include <memory>
#include <numbers>
#include <sstream>
#include <vector>

#include "background/solid_background.h"
#include "mesh/primitives.h"
#include "render/camera.h"
#include "render/grid_sampler.h"
#include "render/parallel_render.h"
#include "render/tracer.h"
#include "scenes/demo_scene.h"

namespace {
constexpr int width = 96;
constexpr int height = 54;
const Colour skyColour(0.44, 0.62, 0.85);

// main.cpp's camera: eye 1.2 up, looking level along +Z, 50 degrees.
const Vector eye(0, 1.2, -6);
const Camera camera(eye, Vector(0, 1.2, 0), Vector(0, 1, 0), 50);

// The demo layout (src/scenes/demo_scene.cpp): front-row slots and spheres.
double slotX(int slot) { return (slot - 3.5) * 1.15; }
const Vector blueMirrorCentre(slotX(0), 0.5, 0.5);
const double blueMirrorRadius = 0.5;
const Vector redCubeCentre(slotX(1), 0.36, 0.5);
struct Ball {
    Vector centre;
    double radius;
};
const std::vector<Ball> spheres = {
    {blueMirrorCentre, 0.5}, {Vector(slotX(4), 0.5, 0.5), 0.5},
    {Vector(-3.5, 3.2, 9), 2.5}, {Vector(3.8, 2.8, 11), 2.5}};

// Stands in for Suzanne: a dense icosphere (20 480 triangles) in each
// monkey's place, so the scene has far more triangles than without a BVH
// could be rendered quickly, and no file is needed.
class DenseMonkeyLoader final : public MeshLoader {
public:
    Mesh load(std::istream&, const MaterialPtr& material,
              const Transform& placement) const override {
        return placeMesh(makeIcosphere(5, material), placement);
    }
};

Scene demoScene() {
    std::istringstream unused;
    return buildDemoScene(DenseMonkeyLoader(), unused);
}

Image renderDemo(const Scene& scene) {
    const SolidBackground sky(skyColour);
    const ParallelRender renderer(ParallelRender::hardwareThreads(),
                                  std::make_shared<GridSampler>(2));
    return renderer.render(camera, Tracer(scene, sky), width, height);
}

// Rendered once and shared by the tests that only look at the picture.
const Scene& scene() {
    static const Scene demo = demoScene();
    return demo;
}
const Image& picture() {
    static const Image image = renderDemo(scene());
    return image;
}

struct Pixel {
    int column;
    int row;
};

// Where a world point appears in the image (the camera looks along +Z).
Pixel project(const Vector& point) {
    const double pitch = 2 * std::tan(25 * std::numbers::pi / 180) / height;
    const Vector d = point - eye;
    return {static_cast<int>(std::floor(width / 2.0 + d.x() / d.z() / pitch)),
            static_cast<int>(std::floor(height / 2.0 - d.y() / d.z() / pitch))};
}

// The rays through a pixel's four anti-aliasing sample points.
std::vector<Ray> sampleRays(int column, int row) {
    std::vector<Ray> rays;
    for (const SamplePoint& p : GridSampler(2).points()) {
        rays.push_back(camera.rayThrough(column + p.x, row + p.y, width, height));
    }
    return rays;
}

double brightness(const Colour& c) { return (c.r() + c.g() + c.b()) / 3; }

bool onFloor(const Hit& hit) { return std::abs(hit.point.y()) < 1e-9 && hit.normal.y() > 0.99; }

// What stands between a point and the light, if anything.
std::optional<Hit> blockerTowardsLight(const Vector& point) {
    const Vector light = scene().lights().front().position();
    const Vector from = point + 1e-6 * Vector(0, 1, 0);
    const auto hit = scene().nearestHit(Ray(from, light - from));
    if (hit && hit->t < 1.0) return hit;
    return std::nullopt;
}

bool onSphere(const Vector& point) {
    for (const Ball& ball : spheres) {
        if (std::abs((point - ball.centre).length() - ball.radius) < 1e-6) return true;
    }
    return false;
}
}

TEST_CASE("The top-centre pixel is the sky colour") {
    const Colour top = picture().pixel(width / 2, 0);
    CHECK(approxEqual(top, skyColour, 1e-12));
}

TEST_CASE("Floor in a sphere's shadow is darker than open floor") {
    // Classify floor pixels by geometry, then compare what was rendered.
    double shadowSum = 0, openSum = 0;
    int shadowCount = 0, openCount = 0;
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            bool allFloor = true, allUnderSphere = true, allOpen = true;
            for (const Ray& ray : sampleRays(column, row)) {
                const auto hit = scene().nearestHit(ray);
                if (!hit || !onFloor(*hit)) {
                    allFloor = false;
                    break;
                }
                const auto blocker = blockerTowardsLight(hit->point);
                allUnderSphere = allUnderSphere && blocker && onSphere(blocker->point);
                allOpen = allOpen && !blocker;
            }
            if (!allFloor) continue;
            const double b = brightness(picture().pixel(column, row));
            if (allUnderSphere) {
                shadowSum += b;
                ++shadowCount;
            } else if (allOpen) {
                openSum += b;
                ++openCount;
            }
        }
    }
    REQUIRE(shadowCount >= 5);
    REQUIRE(openCount >= 100);
    CHECK(shadowSum / shadowCount < 0.6 * (openSum / openCount));
}

TEST_CASE("The blue mirror sphere shows a reflection, not just its own colour") {
    // Its paint (0.35, 0.55, 1.0) always has less red than green. Pixels that
    // are wholly on the sphere and redder than green show the red cube beside it.
    int onMirror = 0, showingRed = 0;
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            bool wholly = true;
            for (const Ray& ray : sampleRays(column, row)) {
                const auto hit = scene().nearestHit(ray);
                wholly = wholly && hit &&
                         std::abs((hit->point - blueMirrorCentre).length() - blueMirrorRadius) < 1e-6;
            }
            if (!wholly) continue;
            ++onMirror;
            const Colour c = picture().pixel(column, row);
            if (c.r() > c.g()) ++showingRed;
        }
    }
    REQUIRE(onMirror >= 20);
    CHECK(showingRed >= 1);
}

TEST_CASE("The floor below the red cube shows some of its red") {
    // The cube's reflection appears where its mirror image (y -> -y) projects.
    const Vector mirrored(redCubeCentre.x(), -redCubeCentre.y(), redCubeCentre.z());
    const Pixel below = project(mirrored);
    const auto hit = scene().nearestHit(camera.rayThroughPixel(below.column, below.row, width, height));
    REQUIRE(hit);
    REQUIRE(onFloor(*hit));
    // Grey floor lit by white light and reflecting blue sky is never redder
    // than green; the floor reflects 25 %, so the red tint is faint but there.
    const Colour reflectingCube = picture().pixel(below.column, below.row);
    CHECK(reflectingCube.r() > reflectingCube.g());

    // Open floor near the bottom reflects the sky, so there it is bluer than red.
    const Colour reflectingSky = picture().pixel(width / 2, height - 1);
    CHECK(reflectingSky.r() < reflectingSky.g());
}

TEST_CASE("The demo renders within a time limit, so the BVH is working") {
    // With the BVH this took about 0.06 s in a Debug build when written; testing
    // every triangle of the two 20 480-triangle stand-ins takes about 6.5 s.
    // Only the render is timed; the scene (and its trees) is built once, shared.
    const Scene& demo = scene();
    const auto start = std::chrono::steady_clock::now();
    const Image image = renderDemo(demo);
    const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
    CHECK(image.width() == width);
    INFO("render took " << elapsed.count() << " s");
    CHECK(elapsed.count() < 1.0);
}
