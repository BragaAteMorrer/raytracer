# Raytracer — individual reconstruction

A small C++20 ray tracer: a pinhole camera, sphere, plane and triangle intersections, nearest-hit selection, diffuse Lambert shading and PNG/JPEG output.

## Run
Open in the Dev Container, or on Debian/Ubuntu install `cmake`, `make`, a C++ compiler, `libpng-dev`, `libjpeg-dev` and Catch2 v3 (optional locally). Then:

```sh
make build
make test
make run
```

`image.png` and `image.jpg` are created in the project root. CTest always runs a dependency-free C++ smoke harness (linked with the image library). For the full Catch2 suite install Catch2 v3 or configure `cmake -S . -B build -DRAYTRACER_FETCH_CATCH2=ON` before `make test`.

## Provenance and review
The geometry, rendering, image, material, scene and output interface code and regression tests were recovered from commits `53749ce` and `f5bf85f` attributed to BragaAteMorrer in the shared repository. The build, Vector, documentation and portable test harness were reconstructed with AI assistance; PNG implementation was adapted to libpng for offline validation. This is a new reconstruction, not an original on-time M1 submission. Review reuse with the course instructor, and review the proposed ADRs and discovery notes before submission. No licence is selected yet.

See `docs/adr/`, `docs/domain/`, `docs/discovery/`, `AGENTS.md` and `CONTRIBUTING.md`.

## M2 extension
Triangle implements the existing Shape interface using Moller–Trumbore intersection; JpegSaver implements ImageSaver using libjpeg. Both preserve the renderer, sphere, plane, scene and image implementations. The demo now includes a blue triangle and exports the same image to both formats. JPEG is lossy; its test compares decoded RGB with a tolerance.

`m1-reconstructed` and `m2-candidate` are local reconstruction tags, not official milestone submissions.
