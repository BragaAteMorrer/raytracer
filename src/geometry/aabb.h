#pragma once

#include "math/vector.h"

class Ray;

// Axis-aligned bounding box: the region between two corners, with faces
// parallel to the axes. Used to skip shapes a ray cannot reach.
class Aabb {
public:
    // The corners may be given in any order; each axis is sorted.
    Aabb(const Vector& a, const Vector& b);

    Vector min() const { return _min; }
    Vector max() const { return _max; }

    // True if the ray passes through the box for some t in [tMin, tMax].
    // A ray starting inside the box, or grazing a face, counts as a hit.
    bool hit(const Ray& ray, double tMin, double tMax) const;

private:
    Vector _min;
    Vector _max;
};

// The smallest box enclosing both boxes.
Aabb unite(const Aabb& a, const Aabb& b);
