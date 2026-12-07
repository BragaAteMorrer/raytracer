#pragma once

#include "mesh/mesh_loader.h"

// Wavefront OBJ: reads "v x y z" vertices and "f" faces. A face lists three
// or more vertices; only the vertex index of "i", "i/t", "i//n" and "i/t/n"
// is used. Indices start at 1; negative ones count back from the last vertex
// read so far. Faces with more than three vertices are split into a fan of
// triangles (correct for convex faces). Comments (#) and other lines (vn, vt,
// o, g, s, usemtl, mtllib...) are ignored.
class ObjMeshLoader final : public MeshLoader {
public:
    Mesh load(std::istream& input, const MaterialPtr& material,
              const Transform& placement) const override;
};
