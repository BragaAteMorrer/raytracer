# 13. Import the client scene format and OBJ assets

## Status

Proposed — student review required. This is a local implementation of the client's set-1 example, not a finalized RFC parser.

## Decision

Use nlohmann/json rather than a handwritten JSON grammar. Import the example's camera, image dimensions, background, ambient, sunlight, reflection count, spheres, planes and meshes. Reject missing required values, unknown object kinds and invalid ranges; ignore unrelated fields until part 01 decides their semantics.

Read OBJ vertex positions and face vertex indices (positive and relative negative indices); accept triangle and convex polygon faces via a fan. Use geometric face normals and the scene's material; do not load textures, MTL or authored normals. Skip zero-area triangles. A per-mesh median-split BVH reduces intersection cost; equal-distance hits prefer original triangle order. Resolve model paths beneath the scene directory only.

## Consequences

The dev container adds the packaged nlohmann/json library. OBJ concave polygons and smooth normals are not yet supported; RFC part 01/02 must settle these requirements. No protocol or conformance claim is made.
