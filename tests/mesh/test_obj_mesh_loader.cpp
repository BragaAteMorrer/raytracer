#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "material/flat_shader.h"
#include "mesh/obj_mesh_loader.h"

namespace {
const auto material = std::make_shared<FlatShader>(Colour(1, 1, 1));

// A unit square in the z = 0 plane, facing -Z, as four vertices.
const std::string square =
    "v 0 0 0\n"
    "v 0 1 0\n"
    "v 1 1 0\n"
    "v 1 0 0\n";

// Callers only know the interface: another format would be another loader.
Mesh load(const std::string& text, const Transform& placement = Transform()) {
    const ObjMeshLoader obj;
    const MeshLoader& loader = obj;
    std::istringstream input(text);
    return loader.load(input, material, placement);
}

// What a ray from (x, y, -1) along +Z hits first.
std::optional<Hit> hitAt(const Mesh& mesh, double x, double y) {
    return mesh.hit(Ray(Vector(x, y, -1), Vector(0, 0, 1)));
}
}

TEST_CASE("Three vertices and one face make one triangle") {
    const Mesh mesh = load("v 0 0 0\nv 0 1 0\nv 1 0 0\nf 1 2 3\n");
    const auto hit = hitAt(mesh, 0.2, 0.2);
    REQUIRE(hit);
    CHECK(hit->t == Catch::Approx(1));
    CHECK(hit->normal.z() == Catch::Approx(-1));
    CHECK(hit->material == material);
    // Outside the triangle's hypotenuse, inside the square.
    CHECK_FALSE(hitAt(mesh, 0.8, 0.8));
    CHECK(mesh.bounds().max().x() == 1);
    CHECK(mesh.bounds().max().y() == 1);
}

TEST_CASE("A face with four vertices makes two triangles") {
    const Mesh mesh = load(square + "f 1 2 3 4\n");
    CHECK(hitAt(mesh, 0.2, 0.2));
    CHECK(hitAt(mesh, 0.8, 0.8));
    CHECK(hitAt(mesh, 0.2, 0.8));
    CHECK(hitAt(mesh, 0.8, 0.2));
}

TEST_CASE("Only the vertex index of each face corner is used") {
    const std::string extra = "vt 0 0\nvt 0 1\nvt 1 1\nvn 0 0 -1\n";
    SECTION("vertex/texture/normal") {
        CHECK(hitAt(load(square + extra + "f 1/1/1 2/2/1 3/3/1\n"), 0.2, 0.5));
    }
    SECTION("vertex//normal") {
        CHECK(hitAt(load(square + extra + "f 1//1 2//1 3//1\n"), 0.2, 0.5));
    }
    SECTION("vertex/texture") {
        CHECK(hitAt(load(square + extra + "f 1/1 2/2 3/3\n"), 0.2, 0.5));
    }
}

TEST_CASE("Negative indices count back from the last vertex read") {
    // -3 -2 -1 are vertices 2, 3, 4: the upper-right half (x + y >= 1),
    // not vertices 1, 2, 3 (the upper-left half).
    const Mesh mesh = load(square + "f -3 -2 -1\n");
    CHECK(hitAt(mesh, 0.8, 0.8));
    CHECK_FALSE(hitAt(mesh, 0.2, 0.2));
    CHECK_FALSE(hitAt(mesh, 0.1, 0.6));
}

TEST_CASE("An index outside the vertices read so far is an error") {
    CHECK_THROWS_AS(load(square + "f 1 2 5\n"), std::runtime_error);
    CHECK_THROWS_AS(load(square + "f 1 2 0\n"), std::runtime_error);
    CHECK_THROWS_AS(load(square + "f -5 1 2\n"), std::runtime_error);
    // A vertex defined after the face does not count yet.
    CHECK_THROWS_AS(load("v 0 0 0\nv 0 1 0\nf 1 2 3\nv 1 0 0\n"), std::runtime_error);
}

TEST_CASE("Malformed lines are errors") {
    CHECK_THROWS_AS(load("v 0 0\n"), std::runtime_error);
    CHECK_THROWS_AS(load("v 0 zero 0\n"), std::runtime_error);
    CHECK_THROWS_AS(load(square + "f 1 2\n"), std::runtime_error);
    CHECK_THROWS_AS(load(square + "f 1 two 3\n"), std::runtime_error);
}

TEST_CASE("A file with no faces is an error") {
    CHECK_THROWS_AS(load(square), std::runtime_error);
    CHECK_THROWS_AS(load(""), std::runtime_error);
}

TEST_CASE("Comments, blank lines and unknown lines are ignored") {
    const Mesh mesh = load(
        "# exported by a modeller\n"
        "mtllib model.mtl\n"
        "o Square\n"
        "\n"
        "v 0 0 0\n"
        "v 0 1 0   # trailing comment\n"
        "   v 1 1 0\n"
        "v 1 0 0\r\n"
        "vt 0.5 0.5\n"
        "vn 0 0 -1\n"
        "s off\n"
        "g group\n"
        "usemtl Material\n"
        "f 1 2 3 4\n");
    CHECK(hitAt(mesh, 0.5, 0.5));
}

TEST_CASE("The placement is applied to every vertex") {
    const Mesh mesh = load(square + "f 1 2 3 4\n",
                           Transform::scaling(Vector(2, 2, 2))
                               .then(Transform::translation(Vector(0, 0, 4))));
    const auto hit = hitAt(mesh, 1.5, 1.5);
    REQUIRE(hit);
    CHECK(hit->t == Catch::Approx(5));
}
