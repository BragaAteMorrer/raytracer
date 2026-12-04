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
