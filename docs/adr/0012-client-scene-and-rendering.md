# 12. Client scene and tile rendering

Status: Proposed — review with the group and the instructor.

Keep the existing M1/M2 demo and geometry, OBJ loader and BVH. Port the useful concepts from PR #1 onto the current main rather than merging the diverged branch wholesale. Add a client-specific material strategy and loader, without changing the existing weighted reflection strategy. Use the packaged nlohmann JSON parser with duplicate-key detection and in-memory model assets.

The controller owns filesystem access. Workers build the scene from the transmitted assets. Render a tile using global image coordinates and one ray through each pixel centre. Return final RGB bytes rather than re-quantising on the controller.

Part 01/03 are merged drafts; the additive shading, normal orientation, secondary-ray offset and tile shape still require review against the final RFC 02/04. The updated implementation follows PR #15 (f51cb62): secondary rays start at the actual hit and reject intersections with t <= 1e-4. The local demo retains its previous offset strategy.

AI-assisted implementation; not yet a certified conformance result.
