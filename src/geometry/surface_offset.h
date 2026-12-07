#pragma once

#include "math/vector.h"

struct Hit;

// Distance secondary rays start from a surface, so they do not re-hit it
// through rounding error ("shadow acne").
inline constexpr double surfaceEpsilon = 1e-6;

// The hit point moved surfaceEpsilon along the normal, on the side the ray came from.
Vector offsetFromSurface(const Hit& hit);
