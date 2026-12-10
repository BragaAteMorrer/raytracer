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

`assets/suzanne.obj` is Suzanne, the monkey head built into Blender (Add → Mesh → Monkey), exported with File → Export → Wavefront (.obj) with "Triangulated Mesh" on and materials off. It was generated with Blender 5.3.0 (507 vertices, 967 triangles), not hand-written; review its reuse with the course instructor like the other recovered content. `make run` needs it: the demo scene (`src/scenes/demo_scene.cpp`) loads two monkeys from it and renders at 1920×1080.

## M3: the render farm

Two more programs render the demo on many machines (design: `docs/adr/0012-render-farm.md`, proposed):

```sh
make worker HOST=<gateway host> PORT=<gateway port>   # start once, leave it running
make controller PORT=<port>                           # renders, saves image.png and image.jpg
```

- **Worker** (`build/raytracer_worker HOST PORT [NAME]`, or `GATEWAY_HOST`, `GATEWAY_PORT`, `WORKER_NAME`): connects through the gateway, renders each tile it is sent on all cores and sends the pixels back. If the connection cannot be made, ends or breaks, it tries again every second, forever, so it serves every group's render in turn. Run it from the project root: it reads `assets/suzanne.obj`.
- **Controller** (`build/raytracer_controller [--port 7000] [--width 1920] [--height 1080] [--tile 32] [--timeout 30] [--deadline 0] [--out image]`): cuts the image into tiles, gives each worker one tile at a time and checks every result. A worker that disconnects, sends a damaged, mislabelled or wrongly sized result, fails a tile, breaks the protocol or holds a tile longer than `--timeout` seconds is dropped and its tile goes to another worker. When no tile is left to start, idle workers copy a tile still in flight; the first valid copy wins. `image.png` is rewritten every 5 seconds while rendering and on Ctrl+C or SIGTERM, so an interrupted render still leaves what was done; `--deadline` stops after that many seconds. Exit code 0 means every tile was rendered, 2 that some are black.

The wire protocol (`src/distributed/protocol.h`) is ours: if the client publishes one, only that file and the scene naming must change. The socket code is POSIX: build in the dev container. `tests/distributed/test_farm.cpp` runs a controller with honest workers and workers that corrupt results, go silent, hang up mid-result or speak HTTP, and checks the image equals a single-machine render.
