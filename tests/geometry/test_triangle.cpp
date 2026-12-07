#include "material/lambert_shader.h"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "geometry/triangle.h"

TEST_CASE("Triangle intersections respect barycentric bounds and positive t") {
    const auto mat = std::make_shared<LambertShader>(Colour(0,0,1));
    const Triangle triangle(Vector(0,0,5), Vector(0,2,5), Vector(2,0,5), mat);
    const auto hit = triangle.hit(Ray(Vector(.5,.5,0), Vector(0,0,2)));
    REQUIRE(hit);
    CHECK(hit->t == Catch::Approx(2.5));
    CHECK(hit->point.x() == Catch::Approx(.5));
    CHECK(hit->point.y() == Catch::Approx(.5));
    CHECK(hit->point.z() == Catch::Approx(5));
    CHECK(hit->normal.z() == Catch::Approx(-1));
    CHECK(hit->material == mat);
    CHECK_FALSE(triangle.hit(Ray(Vector(2,2,0), Vector(0,0,1))));
    CHECK_FALSE(triangle.hit(Ray(Vector(.5,.5,6), Vector(0,0,1))));
    CHECK_FALSE(triangle.hit(Ray(Vector(0,0,0), Vector(1,0,0))));
    CHECK(triangle.hit(Ray(Vector(0,0,0), Vector(0,0,1))));
    CHECK_THROWS(Triangle(Vector(0,0,5),Vector(1,1,5),Vector(2,2,5),mat));
}

TEST_CASE("A triangle's box encloses its three vertices") {
    const auto mat = std::make_shared<LambertShader>(Colour(0,0,1));
    const Triangle triangle(Vector(1,-2,3), Vector(-4,5,0), Vector(2,1,-6), mat);
    const Aabb box = triangle.bounds();
    CHECK(box.min().x() == Catch::Approx(-4));
    CHECK(box.min().y() == Catch::Approx(-2));
    CHECK(box.min().z() == Catch::Approx(-6));
    CHECK(box.max().x() == Catch::Approx(2));
    CHECK(box.max().y() == Catch::Approx(5));
    CHECK(box.max().z() == Catch::Approx(3));
}

TEST_CASE("A transformed triangle moves its vertices and keeps its material") {
    const auto mat = std::make_shared<LambertShader>(Colour(0,0,1));
    const Triangle triangle(Vector(0,0,0), Vector(0,1,0), Vector(1,0,0), mat);
    const Triangle moved = triangle.transformed(
        Transform::scaling(Vector(2,2,2)).then(Transform::translation(Vector(0,0,5))));
    const Aabb box = moved.bounds();
    CHECK(box.min().x() == Catch::Approx(0));
    CHECK(box.min().z() == Catch::Approx(5));
    CHECK(box.max().x() == Catch::Approx(2));
    CHECK(box.max().y() == Catch::Approx(2));
    CHECK(box.max().z() == Catch::Approx(5));
    const auto hit = moved.hit(Ray(Vector(.5,.5,0), Vector(0,0,1)));
    REQUIRE(hit);
    CHECK(hit->t == Catch::Approx(5));
    CHECK(hit->material == mat);
}
