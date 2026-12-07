#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <memory>

#include "geometry/sphere.h"
#include "material/flat_shader.h"
#include "material/lambert_shader.h"
#include "render/fake_shading_context.h"
#include "render/tracer.h"

#include <type_traits>

#include "background/solid_background.h"

using Catch::Matchers::WithinAbs;

namespace {
const Vector origin(0, 0, 0);
const Vector forward(0, 0, 1);
const Colour white(1, 1, 1);
const SolidBackground black(Colour(0, 0, 0));
const SolidBackground sky(Colour(0.44, 0.62, 0.85));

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

TEST_CASE("Lambert facing away from the light shows only the ambient light") {
    const LambertShader shader(Colour(0.5, 1.0, 0.5));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    const FakeShadingContext behind({Light(Vector(0, 0, -10), white)}, Colour(0.2, 0.1, 0.4));
    requireColour(shader.shade(hit, behind), 0.1, 0.1, 0.2);
}

TEST_CASE("Lambert adds ambient light to direct light") {
    const LambertShader shader(Colour(0.5, 0.5, 0.5));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    const FakeShadingContext lit({Light(Vector(0, 0, 10), Colour(0.6, 0.6, 0.6))},
                                 Colour(0.2, 0.2, 0.2));
    requireColour(shader.shade(hit, lit), 0.4, 0.4, 0.4);
}

TEST_CASE("Lambert with no lights shows only the ambient light") {
    const LambertShader shader(Colour(1, 0.5, 0.25));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    const FakeShadingContext dark(std::vector<Light>{}, Colour(0.4, 0.4, 0.4));
    requireColour(shader.shade(hit, dark), 0.4, 0.2, 0.1);
}

TEST_CASE("Lambert does not clamp: savers clamp on output") {
    const LambertShader shader(white);
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    const FakeShadingContext bright({Light(Vector(0, 0, 10), white)}, Colour(0.5, 0.5, 0.5));
    requireColour(shader.shade(hit, bright), 1.5, 1.5, 1.5);
}

TEST_CASE("Flat shading ignores ambient light") {
    const FlatShader shader(Colour(0.3, 0.6, 0.9));
    const Hit hit{1, origin, Vector(0, 0, 1), nullptr, forward};
    const FakeShadingContext ambientOnly(std::vector<Light>{}, Colour(0.5, 0.5, 0.5));
    requireColour(shader.shade(hit, ambientOnly), 0.3, 0.6, 0.9);
}

TEST_CASE("Scene ambient lights the side of a sphere facing away from the light") {
    Scene scene(Light(Vector(0, 0, 100), white));
    scene.setAmbient(Colour(0.1, 0.1, 0.1));
    scene.add(std::make_unique<Sphere>(
        Vector(0, 0, 5), 1, std::make_shared<LambertShader>(Colour(1, 0.5, 0))));
    requireColour(Tracer(scene, black).trace(Ray(origin, forward), 0), 0.1, 0.05, 0);
}

TEST_CASE("Tracer exposes every scene light to materials") {
    Scene scene(Light(Vector(1, 2, 3), white));
    scene.addLight(Light(Vector(4, 5, 6), white));
    const Tracer tracer(scene, black);
    REQUIRE(tracer.lights().size() == 2);
    CHECK(tracer.lights()[0].position().z() == 3);
    CHECK(tracer.lights()[1].position().z() == 6);
}

TEST_CASE("Tracer exposes the scene ambient to materials") {
    Scene scene;
    scene.setAmbient(Colour(0.1, 0.1, 0.2));
    CHECK(approxEqual(Tracer(scene, black).ambient(), Colour(0.1, 0.1, 0.2)));
}

TEST_CASE("A second scene light brightens Lambert without changing the material") {
    const Ray ray(origin, forward);
    Scene scene(Light(Vector(0, 0, -10), Colour(0.25, 0, 0)));
    scene.add(std::make_unique<Sphere>(
        Vector(0, 0, 5), 1, std::make_shared<LambertShader>(white)));
    const Colour oneLight = Tracer(scene, black).trace(ray, 0);

    scene.addLight(Light(Vector(0, 0, -10), Colour(0.5, 0, 0)));
    const Colour twoLights = Tracer(scene, black).trace(ray, 0);

    requireColour(oneLight, 0.25, 0, 0);
    requireColour(twoLights, 0.75, 0, 0);
}

TEST_CASE("Tracer returns the background colour when a ray hits nothing") {
    const Scene scene(Light(origin, white));
    requireColour(Tracer(scene, sky).trace(Ray(origin, forward), 0), 0.44, 0.62, 0.85);
}

TEST_CASE("Tracer shades a hit instead of showing the background behind it") {
    Scene scene(Light(origin, white));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 5), 1, std::make_shared<DepthProbe>()));
    requireColour(Tracer(scene, sky).trace(Ray(origin, forward), 0), 0, 0, 0);
}

TEST_CASE("Tracer traces up to its maximum depth and returns black beyond it") {
    Scene scene(Light(origin, white));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 5), 1, std::make_shared<DepthProbe>()));
    const Tracer tracer(scene, sky, 2);
    requireColour(tracer.trace(Ray(origin, forward), 2), 2, 0, 0);
    requireColour(tracer.trace(Ray(origin, forward), 3), 0, 0, 0);
    requireColour(tracer.trace(Ray(origin, -forward), 3), 0, 0, 0);
}

TEST_CASE("Tracer lets materials trace deeper only below the maximum depth") {
    class DeeperProbe final : public Material {
    public:
        Colour shade(const Hit&, const ShadingContext& context) const override {
            return context.canTraceDeeper() ? Colour(1, 1, 1) : Colour(0, 0, 0);
        }
    };
    Scene scene(Light(origin, white));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 5), 1, std::make_shared<DeeperProbe>()));
    const Tracer tracer(scene, sky, 2);
    CHECK(tracer.canTraceDeeper());
    requireColour(tracer.trace(Ray(origin, forward), 1), 1, 1, 1);
    requireColour(tracer.trace(Ray(origin, forward), 2), 0, 0, 0);
}

TEST_CASE("Tracer uses a maximum depth of 5 by default") {
    CHECK(Tracer::defaultMaxDepth == 5);
}

TEST_CASE("Tracer rejects a negative maximum depth") {
    const Scene scene;
    CHECK_THROWS_AS(Tracer(scene, sky, -1), std::invalid_argument);
}

// Tracer keeps references, so it must not be built from temporaries that die first.
static_assert(!std::is_constructible_v<Tracer, const Scene&, SolidBackground&&>);
static_assert(!std::is_constructible_v<Tracer, Scene&&, const Background&>);
static_assert(std::is_constructible_v<Tracer, const Scene&, const Background&>);

TEST_CASE("Tracer starts at depth zero and shades hits at the requested depth") {
    Scene scene(Light(origin, white));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 5), 1, std::make_shared<DepthProbe>()));
    const Tracer tracer(scene, black);
    CHECK(tracer.depth() == 0);
    requireColour(tracer.trace(Ray(origin, forward), 3), 3, 0, 0);
}

TEST_CASE("A material shades the same through the fake and the real context") {
    const Light light(Vector(3, 4, -10), Colour(0.9, 0.7, 0.5));
    const LambertShader shader(Colour(0.8, 0.6, 0.4));
    const Hit hit{5, Vector(0, 0, 4), Vector(0, 0, -1), nullptr, forward};

    const Scene scene(light);
    const Colour real = shader.shade(hit, Tracer(scene, black));
    const Colour fake = shader.shade(hit, FakeShadingContext(light));
    requireColour(real, fake.r(), fake.g(), fake.b());
}
