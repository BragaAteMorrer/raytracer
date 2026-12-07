#pragma once

#include <istream>

#include "geometry/mesh.h"
#include "material/material.h"
#include "math/transform.h"

// Reads a mesh in some file format. Callers depend on this interface, so a
// new format (PLY, STL...) is a new implementation, not a change here.
class MeshLoader {
public:
    virtual ~MeshLoader() = default;

    // Builds a mesh from the stream, every face with the given material and
    // every vertex moved by placement. Throws std::runtime_error on bad input.
    virtual Mesh load(std::istream& input, const MaterialPtr& material,
                      const Transform& placement) const = 0;
};
