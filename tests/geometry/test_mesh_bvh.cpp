#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <optional>
#include <random>
#include <vector>

#include "geometry/counting_face.h"
#include "geometry/mesh.h"
#include "material/flat_shader.h"
#include "mesh/primitives.h"

namespace {
const auto red = std::make_shared<FlatShader>(Colour(1, 0, 0));
const auto blue = std::make_shared<FlatShader>(Colour(0, 0, 1));

// The simple version: test every triangle, keep the nearest.
std::optional<Hit> bruteForce(const std::vector<Triangle>& triangles, const Ray& ray) {
    std::optional<Hit> closest;
    for (const Triangle& triangle : triangles) {
        const auto hit = triangle.hit(ray);
        if (hit && (!closest || hit->t < closest->t)) {
            closest = hit;
        }
    }
    return closest;
}

void requireSameVector(const Vector& a, const Vector& b) {
    REQUIRE(a.x() == b.x());
    REQUIRE(a.y() == b.y());
    REQUIRE(a.z() == b.z());
}

// Fires 200 rays from a sphere of radius 6 around the origin towards random
// points near the mesh; checks that the mesh and brute force agree exactly.
// Returns how many rays hit, so callers can check the test meant something.
int compareWithBruteForce(const std::vector<Triangle>& triangles, std::mt19937& random) {
    const Mesh mesh(triangles);
    std::uniform_real_distribution<double> unit(-1.0, 1.0);
    int hits = 0;
    for (int i = 0; i < 200; ++i) {
        const Vector origin = 6.0 * Vector(unit(random), unit(random), unit(random) + 1e-9).normalised();
        const Vector target(1.2 * unit(random), 1.2 * unit(random), 1.2 * unit(random));
        const Ray ray(origin, target - origin);

        const auto expected = bruteForce(triangles, ray);
        const auto actual = mesh.hit(ray);
        REQUIRE(actual.has_value() == expected.has_value());
        if (expected) {
            ++hits;
            REQUIRE(actual->t == expected->t);
            requireSameVector(actual->point, expected->point);
            requireSameVector(actual->normal, expected->normal);
            requireSameVector(actual->incoming, expected->incoming);
            REQUIRE(actual->material == expected->material);
        }
    }
    return hits;
}

// Small triangles scattered through the cube [-1, 1]^3, overlapping freely.
std::vector<Triangle> triangleSoup(int count, std::mt19937& random) {
    std::uniform_real_distribution<double> centre(-1.0, 1.0);
    std::uniform_real_distribution<double> corner(-0.2, 0.2);
    std::vector<Triangle> triangles;
    for (int i = 0; i < count; ++i) {
        const Vector c(centre(random), centre(random), centre(random));
        const auto vertex = [&] { return c + Vector(corner(random), corner(random), corner(random)); };
        triangles.emplace_back(vertex(), vertex(), vertex(), i % 2 ? red : blue);
    }
    return triangles;
}
}

TEST_CASE("The mesh finds exactly the hits a brute-force search finds") {
    std::mt19937 random(20261207); // fixed seed: the same rays on every run

    SECTION("in a soup of overlapping random triangles") {
        CHECK(compareWithBruteForce(triangleSoup(500, random), random) > 100);
    }
    SECTION("on a closed icosphere") {
        CHECK(compareWithBruteForce(makeIcosphere(3, red), random) > 50);
    }
    SECTION("on a cube, whose faces lie on its boxes' faces") {
        CHECK(compareWithBruteForce(makeCube(red), random) > 50);
    }
    SECTION("with only a few triangles, in a single leaf") {
        std::vector<Triangle> twoFaces = makeCube(red);
        twoFaces.erase(twoFaces.begin() + 4, twoFaces.end());
        CHECK(compareWithBruteForce(twoFaces, random) > 20);
    }
}

TEST_CASE("Many triangles sharing one centre still build and agree with brute force") {
    std::vector<Triangle> stacked;
    for (int i = 0; i < 40; ++i) {
        const double s = 0.5 + 0.01 * i;
        stacked.emplace_back(Vector(-s, -s, 0), Vector(-s, s, 0), Vector(2 * s, 0, 0), red);
    }
    std::mt19937 random(7);
    CHECK(compareWithBruteForce(stacked, random) > 0);
}

TEST_CASE("A ray hitting one end of a long mesh tests only the triangles in one leaf") {
    // 256 separate triangles in a row along x, facing -Z.
    int calls = 0;
    std::vector<CountingFace> row;
    for (int i = 0; i < 256; ++i) {
        const double x = 2.0 * i;
        row.emplace_back(Triangle(Vector(x, 0, 5), Vector(x, 1, 5), Vector(x + 1, 0, 5), red), calls);
    }
    const BasicMesh<CountingFace> mesh(std::move(row));

    const auto hit = mesh.hit(Ray(Vector(0.2, 0.2, 0), Vector(0, 0, 1)));
    REQUIRE(hit);
    CHECK(calls >= 1);
    CHECK(calls <= 4);
}
