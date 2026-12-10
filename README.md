# Raytracer — individual reconstruction

A C++20 ray tracer with pinhole camera, spheres, planes, triangles, OBJ meshes and BVH, polymorphic shading, shadows, bounded reflections, parallel local rendering and PNG/JPEG output. The M3 integration adds a client-compatible distributed rendering pipeline.

## Run
Open in the Dev Container, or on Debian/Ubuntu install `cmake`, `make`, a C++ compiler, `libpng-dev`, `libjpeg-dev` and Catch2 v3. Then:

```sh
make build
make test
make run
```

`image.png` and `image.jpg` are created in the project root. CTest always runs a dependency-free C++ smoke harness (linked with the image library). Catch2 v3 is required for testing. The dev container installs it; an explicit native build may opt into FetchContent using `make build FETCH_CATCH2=ON`.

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

## M3 distributed renderer (draft)

The M3 branch adds the client JSON scene format, directional lighting, additive reflection, tile rendering, TCP worker/controller and execution reports. Earlier local demo features remain available.

Build in the provided dev container with `make build`; the build type defaults to Release (override `BUILD_TYPE=Debug`). `make build` does not download Catch2 unless explicitly requested. Run `make test` for unit, framing, scheduler and independent TCP peer tests. Native builds also require nlohmann-json3-dev, libssl-dev and Python 3 for integration tests. The historic `raytracer --scene SCENE OUTPUT.png` entry point is also supported.

```sh
make controller SCENE=/path/to/set.json PORT=24600
make worker CONTROLLER=127.0.0.1:24600 GROUP=raytracer LOGIN=alice
```

Start the worker before or after the controller. A worker remains alive and reconnects after each run. The controller alone reads scene/model files and writes `runs/<timestamp>/image.png` and `report.json`. These commands do not build or download anything.

Use the client fixture for local comparison:

```sh
./build/rfc_render /path/to/client/set-1/set.json result.png
./build/rfc_compare /path/to/client/set-1/set.png result.png
```

The comparator reports metrics and supports `--exact` for hand-computed flat scenes; it does not invent the still-pending RFC 07 thresholds. See [M3 RFC status](docs/m3-rfc-status.md) for known gaps. AI-assisted implementation, review and final interoperability testing required.

With Node 24 and a checkout of the client RFC, run the real gateway test:

```sh
python3 tests/distributed/test_gateway.py "$PWD/build/controller" "$PWD/build/worker" "$PWD/build/rfc_compare" /path/to/raytracer-rfc/client/gateway/gateway.ts
```
