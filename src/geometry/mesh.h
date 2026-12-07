#pragma once

#include <concepts>
#include <limits>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "geometry/aabb.h"
#include "geometry/shape.h"
#include "geometry/triangle.h"
#include "math/transform.h"

// What a mesh needs from each face: a hit test and a bounding box.
template <class Face>
concept MeshFace = requires(const Face& face, const Ray& ray) {
    { face.hit(ray) } -> std::same_as<std::optional<Hit>>;
    { face.bounds() } -> std::same_as<Aabb>;
};

// A shape made of many faces, enclosed in one bounding box. A ray that
// misses the box skips every face.
template <MeshFace Face>
class BasicMesh final : public Shape {
public:
    explicit BasicMesh(std::vector<Face> faces);

    std::optional<Hit> hit(const Ray& ray) const override;
    Aabb bounds() const { return _bounds; }

private:
    std::vector<Face> _faces;
    Aabb _bounds;
};

// The mesh used by scenes. BasicMesh is a template only so tests can use
// faces that record how often they are tested; it is compiled once for
// Triangle in mesh.cpp.
using Mesh = BasicMesh<Triangle>;
extern template class BasicMesh<Triangle>;

// Builds a mesh with the transform baked into its vertices, so hit tests
// stay in world space and need no transform of their own.
Mesh placeMesh(const std::vector<Triangle>& triangles, const Transform& placement);

namespace mesh_detail {
// Throws if there is no face: an empty mesh has no box.
template <MeshFace Face>
Aabb enclose(const std::vector<Face>& faces) {
    if (faces.empty()) {
        throw std::invalid_argument("Mesh requires at least one face");
    }
    Aabb box = faces.front().bounds();
    for (const Face& face : faces) {
        box = unite(box, face.bounds());
    }
    return box;
}
}

template <MeshFace Face>
BasicMesh<Face>::BasicMesh(std::vector<Face> faces)
    : _faces(std::move(faces)), _bounds(mesh_detail::enclose(_faces)) {}

template <MeshFace Face>
std::optional<Hit> BasicMesh<Face>::hit(const Ray& ray) const {
    if (!_bounds.hit(ray, 0.0, std::numeric_limits<double>::infinity())) {
        return std::nullopt;
    }
    std::optional<Hit> closest;
    for (const Face& face : _faces) {
        const auto hit = face.hit(ray);
        if (hit && (!closest || hit->t < closest->t)) {
            closest = hit;
        }
    }
    return closest;
}
