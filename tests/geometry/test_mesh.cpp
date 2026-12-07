#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "geometry/mesh.h"
#include "geometry/sphere.h"
#include "material/flat_shader.h"
#include "scene/scene.h"

namespace {
const auto red = std::make_shared<FlatShader>(Colour(1, 0, 0));
const auto blue = std::make_shared<FlatShader>(Colour(0, 0, 1));

// A large triangle facing the camera at depth z.
Triangle wall(double z, const MaterialPtr& material) {
    return Triangle(Vector(-1, -1, z), Vector(-1, 3, z), Vector(3, -1, z), material);
}

// Wraps a triangle and counts how often the mesh asks it for a hit.
class CountingFace {
public:
    CountingFace(Triangle triangle, int& calls)
        : _triangle(std::move(triangle)), _calls(&calls) {}

    std::optional<Hit> hit(const Ray& ray) const {
        ++*_calls;
        return _triangle.hit(ray);
    }
    Aabb bounds() const { return _triangle.bounds(); }

private:
    Triangle _triangle;
    int* _calls;
};
}

TEST_CASE("A mesh returns the nearer of two overlapping triangles") {
    const Ray ray(Vector(0, 0, 0), Vector(0, 0, 1));

    SECTION("when the nearer triangle comes first") {
        const Mesh mesh({wall(5, red), wall(8, blue)});
        const auto hit = mesh.hit(ray);
        REQUIRE(hit);
        CHECK(hit->t == Catch::Approx(5));
        CHECK(hit->material == red);
    }
    SECTION("when the nearer triangle comes last") {
        const Mesh mesh({wall(8, blue), wall(5, red)});
        const auto hit = mesh.hit(ray);
        REQUIRE(hit);
        CHECK(hit->t == Catch::Approx(5));
        CHECK(hit->material == red);
    }
}

TEST_CASE("A ray that misses the mesh's box never tests its triangles") {
    int calls = 0;
    const BasicMesh<CountingFace> mesh({CountingFace(wall(5, red), calls),
                                        CountingFace(wall(8, blue), calls)});

    CHECK_FALSE(mesh.hit(Ray(Vector(10, 10, 0), Vector(0, 0, 1))));
    CHECK(calls == 0);
}

TEST_CASE("A ray that enters the mesh's box tests every triangle") {
    int calls = 0;
    const BasicMesh<CountingFace> mesh({CountingFace(wall(5, red), calls),
                                        CountingFace(wall(8, blue), calls)});

    // Inside the box but outside both triangles' hypotenuse.
    CHECK_FALSE(mesh.hit(Ray(Vector(2.5, 2.5, 0), Vector(0, 0, 1))));
    CHECK(calls == 2);
}

TEST_CASE("A mesh's box encloses all its triangles") {
    const Mesh mesh({wall(5, red), wall(8, blue)});
    const Aabb box = mesh.bounds();
    CHECK(box.min().x() == -1);
    CHECK(box.min().y() == -1);
    CHECK(box.min().z() == 5);
    CHECK(box.max().x() == 3);
    CHECK(box.max().y() == 3);
    CHECK(box.max().z() == 8);
}

TEST_CASE("An empty mesh is rejected") {
    CHECK_THROWS_AS(Mesh(std::vector<Triangle>{}), std::invalid_argument);
}

TEST_CASE("A scene treats a mesh as any other shape") {
    Scene scene;
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 20), 1, blue));
    scene.add(std::make_unique<Mesh>(std::vector<Triangle>{wall(5, red)}));

    const auto hit = scene.nearestHit(Ray(Vector(0, 0, 0), Vector(0, 0, 1)));
    REQUIRE(hit);
    CHECK(hit->t == Catch::Approx(5));
    CHECK(hit->material == red);
}

TEST_CASE("A placed mesh is hit where its transform put it") {
    // A unit triangle at the origin, facing -Z.
    const std::vector<Triangle> model{
        Triangle(Vector(0, 0, 0), Vector(0, 1, 0), Vector(1, 0, 0), red)};
    // Scale by 2, turn to face -X, move 10 along +X.
    const Mesh mesh = placeMesh(model, Transform::scaling(Vector(2, 2, 2))
                                           .then(Transform::rotationY(90))
                                           .then(Transform::translation(Vector(10, 0, 0))));

    const auto hit = mesh.hit(Ray(Vector(0, 0.5, -0.5), Vector(1, 0, 0)));
    REQUIRE(hit);
    CHECK(hit->t == Catch::Approx(10));
    CHECK(hit->normal.x() == Catch::Approx(-1));
    CHECK(hit->material == red);
    // Where the untransformed model was, there is nothing now.
    CHECK_FALSE(mesh.hit(Ray(Vector(0.2, 0.2, -1), Vector(0, 0, 1))));
}
