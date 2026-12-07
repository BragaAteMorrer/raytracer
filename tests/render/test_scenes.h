#pragma once

#include <memory>

#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "image/image.h"
#include "material/lambert_shader.h"
#include "material/reflective_material.h"
#include "mesh/primitives.h"
#include "scene/scene.h"

#include <catch2/catch_test_macros.hpp>

// Shadows, a reflective floor and a BVH mesh: every part of the tracer runs.
inline Scene richScene() {
    Scene scene(Light(Vector(-4, 6, -5), Colour(1, 1, 1)));
    scene.addLight(Light(Vector(5, 3, -2), Colour(0.3, 0.3, 0.5)));
    scene.setAmbient(Colour(0.05, 0.05, 0.05));
    scene.add(std::make_unique<Sphere>(
        Vector(-1.2, 1, 1), 1, std::make_shared<LambertShader>(Colour(1, 0.2, 0.2))));
    scene.add(std::make_unique<Mesh>(placeMesh(
        makeIcosphere(2, std::make_shared<LambertShader>(Colour(0.2, 0.4, 1))),
        Transform::scaling(Vector(0.8, 0.8, 0.8)).then(Transform::translation(Vector(1.3, 0.8, 0.5))))));
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 1, 0),
        std::make_shared<ReflectiveMaterial>(
            std::make_shared<LambertShader>(Colour(0.6, 0.6, 0.6)), 0.4)));
    return scene;
}

// Every pixel bit-for-bit equal.
inline void requireSameImage(const Image& actual, const Image& expected) {
    REQUIRE(actual.width() == expected.width());
    REQUIRE(actual.height() == expected.height());
    for (int row = 0; row < expected.height(); ++row) {
        for (int column = 0; column < expected.width(); ++column) {
            const Colour a = actual.pixel(column, row);
            const Colour e = expected.pixel(column, row);
            if (a.r() != e.r() || a.g() != e.g() || a.b() != e.b()) {
                FAIL("pixel (" << column << ", " << row << ") differs");
            }
        }
    }
}
