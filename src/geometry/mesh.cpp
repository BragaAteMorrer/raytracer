#include "geometry/mesh.h"

// The one compiled copy of the mesh that scenes use.
template class BasicMesh<Triangle>;

Mesh placeMesh(const std::vector<Triangle>& triangles, const Transform& placement) {
    std::vector<Triangle> placed;
    placed.reserve(triangles.size());
    for (const Triangle& triangle : triangles) {
        placed.push_back(triangle.transformed(placement));
    }
    return Mesh(std::move(placed));
}
