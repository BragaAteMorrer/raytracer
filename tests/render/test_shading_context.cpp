#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <memory>

#include "geometry/sphere.h"
#include "material/lambert_shader.h"
#include "render/fake_shading_context.h"
#include "render/tracer.h"

using Catch::Matchers::WithinAbs;

namespace {
const Vector origin(0, 0, 0);
const Vector forward(0, 0, 1);
const Colour white(1, 1, 1);

void requireColour(const Colour& actual, double r, double g, double b) {
    REQUIRE_THAT(actual.r(), WithinAbs(r, 1e-12));
    REQUIRE_THAT(actual.g(), WithinAbs(g, 1e-12));
    REQUIRE_THAT(actual.b(), WithinAbs(b, 1e-12));
}

// Reports the depth the renderer handed to it, to observe the context from a material.
class DepthProbe final : public Material {
public:
    Colour shade(const Hit&, const ShadingContext& context) const override {
        return Colour(context.depth(), 0, 0);
    }
};
}

TEST_CASE("Lambert adds the contribution of every light") {
    const LambertShader grey(Colour(0.5, 0.5, 0.5));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    const FakeShadingContext twoLights({
        Light(Vector(0, 0, 10), Colour(1, 0, 0)),
        Light(Vector(0, 0, 10), Colour(0, 0, 1)),
    });
    requireColour(grey.shade(hit, twoLights), 0.5, 0, 0.5);
}

TEST_CASE("Lambert is black when there are no lights") {
    const LambertShader grey(Colour(0.5, 0.5, 0.5));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    requireColour(grey.shade(hit, FakeShadingContext(std::vector<Light>{})), 0, 0, 0);
}

TEST_CASE("Tracer exposes every scene light to materials") {
    Scene scene(Light(Vector(1, 2, 3), white));
    scene.addLight(Light(Vector(4, 5, 6), white));
    const Tracer tracer(scene);
    REQUIRE(tracer.lights().size() == 2);
    CHECK(tracer.lights()[0].position().z() == 3);
    CHECK(tracer.lights()[1].position().z() == 6);
}

TEST_CASE("Tracer exposes the scene ambient to materials") {
    Scene scene;
    scene.setAmbient(Colour(0.1, 0.1, 0.2));
    CHECK(approxEqual(Tracer(scene).ambient(), Colour(0.1, 0.1, 0.2)));
}

TEST_CASE("A second scene light brightens Lambert without changing the material") {
    const Ray ray(origin, forward);
    Scene scene(Light(Vector(0, 0, -10), Colour(0.25, 0, 0)));
    scene.add(std::make_unique<Sphere>(
        Vector(0, 0, 5), 1, std::make_shared<LambertShader>(white)));
    const Colour oneLight = Tracer(scene).trace(ray, 0);

    scene.addLight(Light(Vector(0, 0, -10), Colour(0.5, 0, 0)));
    const Colour twoLights = Tracer(scene).trace(ray, 0);

    requireColour(oneLight, 0.25, 0, 0);
    requireColour(twoLights, 0.75, 0, 0);
}

TEST_CASE("Tracer returns black when a ray hits nothing") {
    const Scene scene(Light(origin, white));
    requireColour(Tracer(scene).trace(Ray(origin, forward), 0), 0, 0, 0);
}

TEST_CASE("Tracer starts at depth zero and shades hits at the requested depth") {
    Scene scene(Light(origin, white));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 5), 1, std::make_shared<DepthProbe>()));
    const Tracer tracer(scene);
    CHECK(tracer.depth() == 0);
    requireColour(tracer.trace(Ray(origin, forward), 3), 3, 0, 0);
}

TEST_CASE("A material shades the same through the fake and the real context") {
    const Light light(Vector(3, 4, -10), Colour(0.9, 0.7, 0.5));
    const LambertShader shader(Colour(0.8, 0.6, 0.4));
    const Hit hit{5, Vector(0, 0, 4), Vector(0, 0, -1), nullptr, forward};

    const Scene scene(light);
    const Colour real = shader.shade(hit, Tracer(scene));
    const Colour fake = shader.shade(hit, FakeShadingContext(light));
    requireColour(real, fake.r(), fake.g(), fake.b());
}
