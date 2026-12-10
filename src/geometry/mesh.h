#pragma once

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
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

// A shape made of many faces, organised in a bounding volume hierarchy
// (BVH): a tree of boxes, each enclosing the faces below it. A ray only
// tests the faces in the leaves whose boxes it passes through, nearest
// boxes first, and skips any box beyond the nearest hit found so far.
// The answer is the same as testing every face.
template <MeshFace Face>
class BasicMesh final : public Shape {
public:
    // Most faces in one leaf; a node with more is split in two.
    static constexpr std::size_t maxLeafFaces = 4;

    // Reorders the faces into tree order. Throws if there are none.
    explicit BasicMesh(std::vector<Face> faces);

    std::optional<Hit> hit(const Ray& ray) const override;
    Aabb bounds() const { return _nodes.front().bounds; }

private:
    struct Node {
        Aabb bounds;
        std::size_t first; // leaf: first face; inner: index of the second child
        std::size_t count; // leaf: number of faces; inner: 0
        int axis;          // inner: axis split on; the first child follows this node
    };

    std::size_t build(std::size_t first, std::size_t last, int depth);

    std::vector<Face> _faces;
    std::vector<Node> _nodes;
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
// Deep enough for any tree built by median splits (each level halves the faces).
inline constexpr int maxDepth = 64;

// Relative margin past the nearest hit within which boxes are still opened.
// Rounding differences are about 1e-16; this only costs extra visits on near-ties.
inline constexpr double pruneSlack = 1.0 + 1e-9;

inline double component(const Vector& v, int axis) {
    return axis == 0 ? v.x() : axis == 1 ? v.y() : v.z();
}

inline int longestAxis(const Aabb& box) {
    const Vector size = box.max() - box.min();
    if (size.x() >= size.y() && size.x() >= size.z()) return 0;
    return size.y() >= size.z() ? 1 : 2;
}

// Twice the centre of a face's box along an axis (halving would not change the order).
template <MeshFace Face>
double centre(const Face& face, int axis) {
    const Aabb box = face.bounds();
    return component(box.min(), axis) + component(box.max(), axis);
}
}

template <MeshFace Face>
BasicMesh<Face>::BasicMesh(std::vector<Face> faces) : _faces(std::move(faces)) {
    if (_faces.empty()) {
        throw std::invalid_argument("Mesh requires at least one face");
    }
    _nodes.reserve(2 * (_faces.size() / maxLeafFaces + 1));
    build(0, _faces.size(), 0);
}

// Builds the subtree over _faces[first, last) and returns its node's index.
// Split on the longest axis of the node's box, at the median face centre.
template <MeshFace Face>
std::size_t BasicMesh<Face>::build(std::size_t first, std::size_t last, int depth) {
    Aabb box = _faces[first].bounds();
    for (std::size_t i = first + 1; i < last; ++i) {
        box = unite(box, _faces[i].bounds());
    }
    const std::size_t index = _nodes.size();
    _nodes.push_back(Node{box, first, last - first, 0});
    if (last - first <= maxLeafFaces || depth >= mesh_detail::maxDepth - 1) {
        return index;
    }

    const int axis = mesh_detail::longestAxis(box);
    const std::size_t middle = first + (last - first) / 2;
    std::nth_element(_faces.begin() + first, _faces.begin() + middle, _faces.begin() + last,
                     [axis](const Face& a, const Face& b) {
                         return mesh_detail::centre(a, axis) < mesh_detail::centre(b, axis);
                     });
    build(first, middle, depth + 1); // the first child is always index + 1
    const std::size_t second = build(middle, last, depth + 1);
    _nodes[index].first = second;
    _nodes[index].count = 0;
    _nodes[index].axis = axis;
    return index;
}

template <MeshFace Face>
std::optional<Hit> BasicMesh<Face>::hit(const Ray& ray) const {
    std::optional<Hit> closest;
    double nearest = std::numeric_limits<double>::infinity();
    std::array<std::size_t, mesh_detail::maxDepth + 1> pending{};
    std::size_t size = 0;
    pending[size++] = 0;

    while (size > 0) {
        const Node& node = _nodes[pending[--size]];
        // A box entered after the nearest hit cannot hold a nearer one. The
        // box's entry t and a face's hit t are rounded differently, so allow
        // a little slack: a face a rounding step nearer is not skipped.
        if (!node.bounds.hit(ray, ray.minT(), nearest * mesh_detail::pruneSlack)) {
            continue;
        }
        if (node.count > 0) {
            for (std::size_t i = node.first; i < node.first + node.count; ++i) {
                const auto hit = _faces[i].hit(ray);
                if (hit && hit->t > ray.minT() && hit->t < nearest) {
                    closest = hit;
                    nearest = hit->t;
                }
            }
            continue;
        }
        // The first child holds the lower centres: visit it first when the
        // ray travels up the split axis, so near hits shrink the search early.
        const std::size_t lower = &node - _nodes.data() + 1;
        const std::size_t upper = node.first;
        const bool forward = mesh_detail::component(ray.direction(), node.axis) >= 0;
        pending[size++] = forward ? upper : lower;
        pending[size++] = forward ? lower : upper;
    }
    return closest;
}
