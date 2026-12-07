#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "mesh/obj_mesh_loader.h"
#include "mesh/primitives.h"
#include "scenes/demo_scene.h"

namespace {
// Stands in for the OBJ loader: reads the whole stream, remembers it, and
// returns a unit cube placed where the monkey would go.
class FakeLoader final : public MeshLoader {
public:
    Mesh load(std::istream& input, const MaterialPtr& material,
              const Transform& placement) const override {
        std::ostringstream text;
        text << input.rdbuf();
        received.push_back(text.str());
        return placeMesh(makeCube(material), placement);
    }
    mutable std::vector<std::string> received;
};

// Sweeps a horizontal row of rays along +Z at height y, from x = -8 to 8,
// and counts the separate objects hit whose hit point satisfies keep.
template <class Keep>
int objectsAcross(const Scene& scene, double y, Keep keep) {
    int objects = 0;
    bool inside = false;
    for (double x = -8; x <= 8; x += 0.005) {
        const auto hit = scene.nearestHit(Ray(Vector(x, y, -10), Vector(0, 0, 1)));
        const bool counted = hit && keep(*hit);
        if (counted && !inside) ++objects;
        inside = counted;
    }
    return objects;
}

const std::string monkeyText = "# a monkey\nv 0 0 0\n";
}

TEST_CASE("The demo scene loads both monkeys from the same OBJ text") {
    FakeLoader loader;
    std::istringstream monkey(monkeyText);
    buildDemoScene(loader, monkey);
    REQUIRE(loader.received.size() == 2);
    CHECK(loader.received[0] == monkeyText);
    CHECK(loader.received[1] == monkeyText);
}

TEST_CASE("The demo scene is lit from up and to the left with a little ambient light") {
    FakeLoader loader;
    std::istringstream monkey(monkeyText);
    const Scene scene = buildDemoScene(loader, monkey);
    REQUIRE(scene.lights().size() == 1);
    const Vector light = scene.lights()[0].position();
    CHECK(light.x() == -8);
    CHECK(light.y() == 10);
    CHECK(light.z() == -6);
    CHECK(scene.ambient().r() == Catch::Approx(0.08));
    CHECK(scene.ambient().g() == Catch::Approx(0.08));
    CHECK(scene.ambient().b() == Catch::Approx(0.08));
}

TEST_CASE("The demo floor is the plane y = 0") {
    FakeLoader loader;
    std::istringstream monkey(monkeyText);
    const Scene scene = buildDemoScene(loader, monkey);
    const auto hit = scene.nearestHit(Ray(Vector(0.3, 5, -4), Vector(0, -1, 0)));
    REQUIRE(hit);
    CHECK(hit->point.y() == Catch::Approx(0).margin(1e-12));
    CHECK(hit->normal.y() == Catch::Approx(1));
}

TEST_CASE("Eight objects stand in a row in front, on the floor") {
    FakeLoader loader;
    std::istringstream monkey(monkeyText);
    const Scene scene = buildDemoScene(loader, monkey);
    const auto inFront = [](const Hit& hit) { return hit.point.z() < 3; };
    CHECK(objectsAcross(scene, 0.3, inFront) == 8);
    // Nothing in the row floats: just above the floor every object is there too.
    CHECK(objectsAcross(scene, 0.05, inFront) == 8);
}

TEST_CASE("Two large spheres float behind the row") {
    FakeLoader loader;
    std::istringstream monkey(monkeyText);
    const Scene scene = buildDemoScene(loader, monkey);
    const auto behind = [](const Hit& hit) { return hit.point.z() > 5; };
    // Above the front row, only the two spheres are hit.
    CHECK(objectsAcross(scene, 3, behind) == 2);
    CHECK(objectsAcross(scene, 3, [](const Hit&) { return true; }) == 2);
    // They float: there is a gap between them and the floor at their centre.
    CHECK(objectsAcross(scene, 0.1, behind) == 0);
}

TEST_CASE("The demo scene works with the real OBJ loader") {
    std::istringstream monkey("v 0 0 0\nv 0 1 0\nv 1 0 0\nv 0 0 1\nf 1 2 3\nf 1 3 4\nf 1 4 2\nf 2 4 3\n");
    CHECK_NOTHROW(buildDemoScene(ObjMeshLoader(), monkey));

    std::istringstream broken("v 0 0 0\nf 1 2 3\n");
    CHECK_THROWS_AS(buildDemoScene(ObjMeshLoader(), broken), std::runtime_error);
}
