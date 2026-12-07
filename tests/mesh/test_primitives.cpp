#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <cmath>
#include <memory>
#include <stdexcept>
#include <vector>

#include "geometry/mesh.h"
#include "material/flat_shader.h"
#include "mesh/primitives.h"

namespace {
const auto material = std::make_shared<FlatShader>(Colour(1, 1, 1));

Vector centroid(const Triangle& triangle) {
    const auto [a, b, c] = triangle.vertices();
    return (1.0 / 3.0) * (a + b + c);
}

// Both shapes are centred on the origin, so outward means away from it.
void requireNormalsPointOutward(const std::vector<Triangle>& triangles) {
    REQUIRE_FALSE(triangles.empty());
    for (const Triangle& triangle : triangles) {
        CHECK(triangle.normal().dot(centroid(triangle)) > 0);
    }
}
}

TEST_CASE("A cube has 12 triangles") {
    CHECK(makeCube(material).size() == 12);
}

TEST_CASE("A cube's corners are at plus or minus one on every axis") {
    const auto cube = makeCube(material);
    REQUIRE_FALSE(cube.empty());
    for (const Triangle& triangle : cube) {
        for (const Vector& vertex : triangle.vertices()) {
            CHECK(std::abs(vertex.x()) == 1);
            CHECK(std::abs(vertex.y()) == 1);
            CHECK(std::abs(vertex.z()) == 1);
        }
    }
}

TEST_CASE("Every cube normal points outward") {
    requireNormalsPointOutward(makeCube(material));
}

TEST_CASE("A cube mesh is hit on the face towards the ray") {
    const Mesh cube(makeCube(material));
    const auto hit = cube.hit(Ray(Vector(0.3, -0.2, -5), Vector(0, 0, 1)));
    REQUIRE(hit);
    CHECK(hit->t == Catch::Approx(4));
    CHECK(hit->normal.z() == Catch::Approx(-1));
    CHECK(hit->material == material);
}

TEST_CASE("An icosphere has 20 triangles at level 0 and four times more per level") {
    CHECK(makeIcosphere(0, material).size() == 20);
    CHECK(makeIcosphere(1, material).size() == 80);
    CHECK(makeIcosphere(2, material).size() == 320);
}

TEST_CASE("Every icosphere vertex is at distance 1 from the centre") {
    for (const int level : {0, 1, 2}) {
        const auto sphere = makeIcosphere(level, material);
        REQUIRE_FALSE(sphere.empty());
        for (const Triangle& triangle : sphere) {
            for (const Vector& vertex : triangle.vertices()) {
                CHECK(vertex.length() == Catch::Approx(1).margin(1e-12));
            }
        }
    }
}

TEST_CASE("Every icosphere normal points outward") {
    for (const int level : {0, 1, 2}) {
        requireNormalsPointOutward(makeIcosphere(level, material));
    }
}

TEST_CASE("An icosphere cannot have a negative level") {
    CHECK_THROWS_AS(makeIcosphere(-1, material), std::invalid_argument);
}
