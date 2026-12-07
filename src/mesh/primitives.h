#pragma once

#include <vector>

#include "geometry/triangle.h"

// Triangle lists for common shapes, centred on the origin with outward
// normals. Size and place them with placeMesh and a Transform.

// The cube from (-1, -1, -1) to (1, 1, 1): 12 triangles, two per face.
std::vector<Triangle> makeCube(const MaterialPtr& material);

// A sphere of radius 1 built from an icosahedron. Each subdivision splits
// every triangle into four and pushes the new vertices onto the sphere:
// 20 * 4^subdivisions triangles. Level 1 (80) gives a low-poly look.
// Throws std::invalid_argument if subdivisions is negative.
std::vector<Triangle> makeIcosphere(int subdivisions, const MaterialPtr& material);
