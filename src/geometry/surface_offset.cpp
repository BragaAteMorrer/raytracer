#include "geometry/surface_offset.h"

#include "geometry/hit.h"

Vector offsetFromSurface(const Hit& hit) {
    const bool rayHitsFront = hit.normal.dot(hit.incoming) < 0.0;
    const Vector towardsRay = rayHitsFront ? hit.normal : -hit.normal;
    return hit.point + surfaceEpsilon * towardsRay;
}
