#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "math/transform.h"

namespace {
void requireVector(const Vector& actual, double x, double y, double z) {
    CHECK(actual.x() == Catch::Approx(x).margin(1e-12));
    CHECK(actual.y() == Catch::Approx(y).margin(1e-12));
    CHECK(actual.z() == Catch::Approx(z).margin(1e-12));
}
}

TEST_CASE("The default transform leaves a point where it is") {
    requireVector(Transform().apply(Vector(1, -2, 3)), 1, -2, 3);
}

TEST_CASE("Scaling multiplies each coordinate by its own factor") {
    requireVector(Transform::scaling(Vector(2, 3, -1)).apply(Vector(1, 1, 1)), 2, 3, -1);
}

TEST_CASE("Translation moves a point") {
    requireVector(Transform::translation(Vector(1, -2, 5)).apply(Vector(1, 1, 1)), 2, -1, 6);
}

TEST_CASE("Rotating by 90 degrees around Y turns +X into -Z") {
    const Transform turn = Transform::rotationY(90);
    requireVector(turn.apply(Vector(1, 0, 0)), 0, 0, -1);
    requireVector(turn.apply(Vector(0, 0, 1)), 1, 0, 0);
    requireVector(turn.apply(Vector(0, 7, 0)), 0, 7, 0);
}

TEST_CASE("Scaling by 2 then moving by (1, 0, 0) turns (1, 0, 0) into (3, 0, 0)") {
    const Transform t = Transform::scaling(Vector(2, 2, 2))
                            .then(Transform::translation(Vector(1, 0, 0)));
    requireVector(t.apply(Vector(1, 0, 0)), 3, 0, 0);
}

TEST_CASE("Scale, then rotate, then move are applied in that order") {
    const Transform scale = Transform::scaling(Vector(2, 1, 1));
    const Transform rotate = Transform::rotationY(90);
    const Transform move = Transform::translation(Vector(1, 0, 0));
    const Vector point(1, 0, 0);

    SECTION("scale, rotate, move") {
        // (1,0,0) -> (2,0,0) -> (0,0,-2) -> (1,0,-2)
        requireVector(scale.then(rotate).then(move).apply(point), 1, 0, -2);
    }
    SECTION("the result matches applying each step by hand") {
        const Vector byHand = move.apply(rotate.apply(scale.apply(point)));
        const Vector combined = scale.then(rotate).then(move).apply(point);
        requireVector(combined, byHand.x(), byHand.y(), byHand.z());
    }
    SECTION("other orders give other results") {
        // move, rotate, scale: (1,0,0) -> (2,0,0) -> (0,0,-2) -> (0,0,-2)
        requireVector(move.then(rotate).then(scale).apply(point), 0, 0, -2);
        // rotate, scale, move: (1,0,0) -> (0,0,-1) -> (0,0,-1) -> (1,0,-1)
        requireVector(rotate.then(scale).then(move).apply(point), 1, 0, -1);
    }
    SECTION("grouping does not matter, only order") {
        requireVector(scale.then(rotate.then(move)).apply(point), 1, 0, -2);
    }
}
