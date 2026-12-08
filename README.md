# Raytracer — individual reconstruction

A small C++20 ray tracer: a pinhole camera, sphere, plane and triangle intersections, nearest-hit selection, polymorphic shading strategies, point lighting and PNG/JPEG output.

## Run
Open in the Dev Container, or on Debian/Ubuntu install `cmake`, `make`, a C++ compiler, `libpng-dev`, `libjpeg-dev`, `nlohmann-json3-dev` and Catch2 v3. Then:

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

## M3 — distributed rendering foundation (provisional)

Directional sunlight, hard shadows, ambient light, background, mirror recursion, OBJ meshes with a per-mesh BVH, JSON scenes and global-coordinate tile rendering are available. The final RFC may require adjustments. Build in the updated dev container, then render the client's scene locally:

```sh
./build/raytracer --scene /path/to/raytracer-rfc/client/set-1/set.json set.png
```

This is not yet a distributed worker/controller. See proposed ADRs 0012 and 0013 for assumptions and limitations.
