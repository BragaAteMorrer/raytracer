#pragma once

#include <array>

#include "math/vector.h"

// An affine transform of points: a 3x3 linear part (scale, rotation)
// followed by a translation. Combine steps with then(); the usual order
// for placing a model is scale, then rotate, then move:
//   Transform::scaling(s).then(Transform::rotationY(a)).then(Transform::translation(p))
class Transform {
public:
    // The identity: leaves every point unchanged.
    Transform();

    static Transform scaling(const Vector& factors);
    // Counter-clockwise looking down -Y (from +Y): +X turns towards -Z.
    static Transform rotationY(double degrees);
    static Transform translation(const Vector& offset);

    // This transform followed by next.
    Transform then(const Transform& next) const;

    Vector apply(const Vector& point) const;

private:
    using Matrix = std::array<std::array<double, 3>, 3>;
    Transform(const Matrix& linear, const Vector& offset);

    Matrix _linear;
    Vector _offset;
};
