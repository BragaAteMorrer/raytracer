#include "mesh/primitives.h"

#include <array>
#include <cmath>
#include <stdexcept>

namespace {
// Corners counter-clockwise when seen from outside, so the triangle's
// normal (b - a) x (c - a) points outward.
struct Corners {
    Vector a, b, c;
};

std::vector<Triangle> toTriangles(const std::vector<Corners>& faces, const MaterialPtr& material) {
    std::vector<Triangle> triangles;
    triangles.reserve(faces.size());
    for (const Corners& face : faces) {
        triangles.emplace_back(face.a, face.b, face.c, material);
    }
    return triangles;
}

std::vector<Corners> icosahedron() {
    const double t = (1.0 + std::sqrt(5.0)) / 2.0; // golden ratio
    const std::array<Vector, 12> v = {
        Vector(-1, t, 0).normalised(), Vector(1, t, 0).normalised(),
        Vector(-1, -t, 0).normalised(), Vector(1, -t, 0).normalised(),
        Vector(0, -1, t).normalised(), Vector(0, 1, t).normalised(),
        Vector(0, -1, -t).normalised(), Vector(0, 1, -t).normalised(),
        Vector(t, 0, -1).normalised(), Vector(t, 0, 1).normalised(),
        Vector(-t, 0, -1).normalised(), Vector(-t, 0, 1).normalised()};
    const int faces[20][3] = {
        {0, 11, 5}, {0, 5, 1},  {0, 1, 7},   {0, 7, 10}, {0, 10, 11},
        {1, 5, 9},  {5, 11, 4}, {11, 10, 2}, {10, 7, 6}, {7, 1, 8},
        {3, 9, 4},  {3, 4, 2},  {3, 2, 6},   {3, 6, 8},  {3, 8, 9},
        {4, 9, 5},  {2, 4, 11}, {6, 2, 10},  {8, 6, 7},  {9, 8, 1}};
    std::vector<Corners> result;
    for (const auto& face : faces) {
        result.push_back({v[face[0]], v[face[1]], v[face[2]]});
    }
    return result;
}

// The middle of an edge, pushed out onto the unit sphere. a + b and b + a
// are equal, so neighbouring triangles share the same new vertex.
Vector midpointOnSphere(const Vector& a, const Vector& b) {
    return (a + b).normalised();
}

// Splits each triangle into four, keeping the corner order (and so the normal).
std::vector<Corners> subdivide(const std::vector<Corners>& faces) {
    std::vector<Corners> result;
    result.reserve(faces.size() * 4);
    for (const Corners& f : faces) {
        const Vector ab = midpointOnSphere(f.a, f.b);
        const Vector bc = midpointOnSphere(f.b, f.c);
        const Vector ca = midpointOnSphere(f.c, f.a);
        result.push_back({f.a, ab, ca});
        result.push_back({f.b, bc, ab});
        result.push_back({f.c, ca, bc});
        result.push_back({ab, bc, ca});
    }
    return result;
}
}

std::vector<Triangle> makeCube(const MaterialPtr& material) {
    // Each face: its outward normal n and two edge directions with u x v = n.
    struct Face {
        Vector n, u, v;
    };
    const Vector x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
    const std::array<Face, 6> faces = {{
        {x, y, z}, {-x, z, y}, {y, z, x}, {-y, x, z}, {z, x, y}, {-z, y, x}}};

    std::vector<Corners> corners;
    for (const Face& f : faces) {
        const Vector p0 = f.n - f.u - f.v;
        const Vector p1 = f.n + f.u - f.v;
        const Vector p2 = f.n + f.u + f.v;
        const Vector p3 = f.n - f.u + f.v;
        corners.push_back({p0, p1, p2});
        corners.push_back({p0, p2, p3});
    }
    return toTriangles(corners, material);
}

std::vector<Triangle> makeIcosphere(int subdivisions, const MaterialPtr& material) {
    if (subdivisions < 0) {
        throw std::invalid_argument("Icosphere subdivisions must not be negative");
    }
    std::vector<Corners> faces = icosahedron();
    for (int level = 0; level < subdivisions; ++level) {
        faces = subdivide(faces);
    }
    return toTriangles(faces, material);
}
