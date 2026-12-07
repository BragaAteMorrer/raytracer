# Raytracer — individual reconstruction

A small C++20 ray tracer: a pinhole camera, sphere, plane and triangle intersections, nearest-hit selection, polymorphic shading strategies, point lighting and PNG/JPEG output.

## Run
Open in the Dev Container, or on Debian/Ubuntu install `cmake`, `make`, a C++ compiler, `libpng-dev`, `libjpeg-dev` and Catch2 v3. Then:

```sh
make build
make test
make run
```

`image.png` and `image.jpg` are created in the project root. CTest always runs a dependency-free C++ smoke harness (linked with the image library). Catch2 v3 is required for testing and is automatically fetched by CMake if unavailable.

## Provenance and review
The geometry, rendering, image, material, scene and output interface code and regression tests were recovered from commits `53749ce` and `f5bf85f` attributed to BragaAteMorrer in the shared repository. The build, Vector, documentation and portable test harness were reconstructed with AI assistance; PNG encoding initially used libpng for offline validation. It was subsequently migrated to LodePNG, with libpng retained for independent decoding tests. This is a new reconstruction, not an original on-time M1 submission. Review reuse with the course instructor, and review the proposed ADRs and discovery notes before submission. No licence is selected yet.

See `docs/adr/`, `docs/domain/`, `docs/discovery/`, `AGENTS.md` and `CONTRIBUTING.md`.

## M2 extension
Triangle implements the existing Shape interface using Moller–Trumbore intersection; JpegSaver implements ImageSaver using libjpeg. Both preserve the renderer, sphere, plane, scene and image implementations. The demo now includes a blue triangle and exports the same image to both formats. JPEG is lossy; its test compares decoded RGB with a tolerance.

`m1-reconstructed` and `m2-candidate` are local reconstruction tags, not official milestone submissions.

## Architecture compliance improvements

- Abstract Material interface.
- FlatShader and LambertShader strategies.
- Point light with position and RGB colour.
- Immutable shared materials.
- LodePNG encoding with pinned upstream revision.
- Independent PNG decoding tests using libpng.

See ADRs 0010 and 0011 for the proposed decisions.

## Meshes and assets

`ObjMeshLoader` reads Wavefront OBJ through the `MeshLoader` interface; a new format would be a new loader class. Only `v` and `f` lines are used, and faces with more than three vertices are split into triangles.

`assets/suzanne.obj` is Suzanne, the monkey head built into Blender (Add → Mesh → Monkey), exported with File → Export → Wavefront (.obj) with "Triangulated Mesh" on and materials off. It is generated with Blender, not hand-written; record the Blender version used when adding it, and review its reuse with the course instructor like the other recovered content. `make run` needs it: the demo scene (`src/scenes/demo_scene.cpp`) loads two monkeys from it and renders at 1920×1080.
