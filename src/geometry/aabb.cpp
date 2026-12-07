#include "geometry/aabb.h"

#include <algorithm>
#include <utility>

#include "geometry/ray.h"

namespace {
// Narrows [tEnter, tExit] to where the ray is between two parallel planes
// (one slab). Returns false once the interval is empty.
bool clipToSlab(double origin, double direction, double low, double high,
                double& tEnter, double& tExit) {
    if (direction == 0.0) {
        // Parallel to the slab: dividing would give inf or NaN, so check the
        // origin instead. The ray is inside the slab forever, or never.
        return origin >= low && origin <= high;
    }
    const double inverse = 1.0 / direction;
    double tNear = (low - origin) * inverse;
    double tFar = (high - origin) * inverse;
    if (inverse < 0.0) {
        std::swap(tNear, tFar);
    }
    tEnter = std::max(tEnter, tNear);
    tExit = std::min(tExit, tFar);
    return tEnter <= tExit;
}
}

Aabb::Aabb(const Vector& a, const Vector& b)
    : _min(componentMin(a, b)), _max(componentMax(a, b)) {}

bool Aabb::hit(const Ray& ray, double tMin, double tMax) const {
    const Vector origin = ray.origin();
    const Vector direction = ray.direction();
    double tEnter = tMin;
    double tExit = tMax;
    return clipToSlab(origin.x(), direction.x(), _min.x(), _max.x(), tEnter, tExit)
        && clipToSlab(origin.y(), direction.y(), _min.y(), _max.y(), tEnter, tExit)
        && clipToSlab(origin.z(), direction.z(), _min.z(), _max.z(), tEnter, tExit);
}

Aabb unite(const Aabb& a, const Aabb& b) {
    return {componentMin(a.min(), b.min()), componentMax(a.max(), b.max())};
}
