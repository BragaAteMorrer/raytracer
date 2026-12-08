#include <catch2/catch_test_macros.hpp>
#include <sstream>
#include "geometry/mesh.h"
#include "material/lambert_shader.h"

TEST_CASE("OBJ mesh translates vertices and triangulates quads with negative indices") {
    std::istringstream obj("v -1 -1 0\nv 1 -1 0\nv 1 1 0\nv -1 1 0\nf -4/1/1 -3/2/1 -2/3/1 -1/4/1\n");
    Mesh mesh(obj, Vector(0, 0, 5), std::make_shared<LambertShader>(Colour(1, 1, 1)));
    CHECK(mesh.triangleCount() == 2);
    for (const auto& origin : {Vector(-0.5, 0.5, 0), Vector(0.5, -0.5, 0)}) {
        const auto hit = mesh.hit(Ray(origin, Vector(0, 0, 1)));
        REQUIRE(hit);
        CHECK(hit->t == 5);
    }
    CHECK_FALSE(mesh.hit(Ray(Vector(2, 0, 0), Vector(0, 0, 1))));
}

TEST_CASE("OBJ mesh rejects invalid references") {
    std::istringstream obj("v 0 0 0\nf 1 2 3\n");
    CHECK_THROWS(Mesh(obj, Vector(0, 0, 0), std::make_shared<LambertShader>(Colour(1, 1, 1))));
}

TEST_CASE("OBJ BVH finds nearest hit across internal nodes") {
    std::stringstream obj;
    for (int z = 9; z >= 1; --z) {
        obj << "v -1 -1 " << z << "\nv 1 -1 " << z << "\nv 0 1 " << z << "\nf -3 -2 -1\n";
    }
    Mesh mesh(obj, Vector(0, 0, 0), std::make_shared<LambertShader>(Colour(1, 1, 1)));
    REQUIRE(mesh.triangleCount() == 9);
    const auto hit = mesh.hit(Ray(Vector(0, 0, 0), Vector(0, 0, 2)));
    REQUIRE(hit);
    CHECK(hit->t == 0.5);
}
