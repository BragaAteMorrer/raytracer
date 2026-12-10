# Discovery Report — Raytracer

## 1. Project context

The objective is to develop a small ray tracing engine
in C++ while applying software engineering principles,
domain modelling, automated testing and architectural
decision-making.

The project must remain maintainable when the client
introduces new requirements.

## 2. Client requirements

The documented client requests include:

- A reproducible cross-platform development environment.
- Clear build, execution and testing commands.
- A testing framework suitable for TDD.
- A mathematical model for vectors and rays.
- Geometric objects and intersection calculations.
- A pinhole camera and RGB image representation.
- Diffuse lighting and material representation.
- PNG image export.
- An extensible architecture supporting future changes.

The subsequent M2 request introduces triangle geometry
and JPEG image export.

M3 adds the render-farm requirements from the shared [RFC overview](https://github.com/glassworks/raytracer-rfc/blob/851fe76e52debc59d886a447254e3f7c27b11a43/rfc/00-overview.md): interoperable TCP workers and controllers, controller-only scene access, worker reconnection, reassignment, PNG and execution reports, and offline C++ execution in the dev container.

These requirements are derived from the course Discord
messages dated 16–23 November 2026.

The original client interview notes are unavailable in
this reconstruction. No additional client statements
are attributed without supporting evidence.

## 3. State of the art

### Pixar RenderMan

A professional rendering solution used in animation
and visual effects production. It illustrates the
complexity of production rendering pipelines.

Its scope is considerably larger than this project.

Reference: https://renderman.pixar.com/

### Blender Cycles

An open-source path tracing engine supporting
production rendering features.

Cycles can also be built as a standalone application.
The engine is distributed under the Apache 2.0 licence.

Its architecture illustrates the value of separating
geometry, shading and rendering responsibilities.

Reference: https://github.com/blender/cycles

### PBRT

A reference implementation accompanying the book
Physically Based Rendering: From Theory to Implementation.

It provides a useful starting point for understanding
ray intersections, cameras and lighting algorithms.

Reference: https://pbr-book.org/

### Conclusion

Using a complete existing rendering engine would reduce
the educational value of the project.

A small custom C++ implementation is therefore proposed,
while established image encoding libraries avoid
unnecessary implementation of compression algorithms.

## 4. Functional requirements

- FR01: Represent three-dimensional vectors and rays.
- FR02: Calculate ray and shape intersections.
- FR03: Select the nearest valid intersection.
- FR04: Generate rays through camera pixel centres.
- FR05: Calculate diffuse surface lighting.
- FR06: Store rendered RGB pixels in an image.
- FR07: Encode the rendered image as PNG.

The subsequent M2 requirements are:

- FR08: Support triangle geometry.
- FR09: Encode the rendered image as JPEG.
- FR10: Validate and load the client's versioned JSON scene and OBJ assets.
- FR11: Render global-coordinate rectangular tasks using the common rules.
- FR12: Exchange framed JSON messages with independently implemented peers.
- FR13: Requeue interrupted work and assemble final RGB bytes.
- FR14: Save image and run report with worker, task and timing information.

## 5. Non-functional requirements

- Maintainability: separate domain responsibilities.
- Portability: provide a consistent container environment.
- Testability: isolate mathematical and rendering logic.
- Extensibility: introduce shapes and output formats
  without rewriting the renderer.
- Reproducibility: document dependencies and build commands.
- Readability: favour clear interfaces and simple C++.
- Reliability: test intersection boundaries and image output.

These are proposed engineering criteria. Quantitative
performance targets have not been confirmed.

## 6. Domain analysis

A camera generates a ray for each pixel.

The scene evaluates intersections against its shapes
and selects the nearest strictly positive intersection.

The resulting hit contains the position, normal and
material information required to calculate surface colour.

Diffuse Lambert shading uses the dot product between
the surface normal and light direction.

The rendered RGB image is independent of its final
encoding, allowing multiple output formats.

## 7. Technical strategy

The implementation uses C++20 with:

- CMake for build configuration.
- CTest for test execution.
- Catch2 for unit and regression testing.
- Make for convenient development commands.
- Docker Dev Containers for reproducibility.
- GitHub Actions for continuous integration.
- ADRs for documenting architectural decisions.

Shape and ImageSaver interfaces provide extension points
for geometry and image encoding.

The implementation uses LodePNG for PNG encoding and libjpeg for JPEG encoding. Libpng is retained for independent decoding tests.
These dependency choices are documented in the ADRs.

## 8. Risks and constraints

| Risk | Mitigation |
|---|---|
| Incorrect intersection mathematics | Unit and regression tests |
| Platform-specific dependencies | Shared development container |
| Excessive architectural coupling | Small polymorphic interfaces |
| Changing requirements | Open/Closed Principle |
| Lossy JPEG compression | Tolerance-based decoding tests |
| Missing client interview evidence | Explicitly document uncertainty |
| Unclear licensing requirements | Request approval before publication |

## 9. Acceptance criteria

- The project builds in the development container.
- Automated tests execute successfully.
- The renderer produces a valid PNG image.
- The M2 renderer supports triangle intersections.
- The M2 renderer produces a decodable JPEG image.
- Core rendering contracts remain stable when extended.
- Architectural decisions and limitations are documented.

## 10. Scope and limitations

The implementation is an educational ray tracer, not a complete physically based renderer. Local rendering supports flat, Lambert and reflective materials, shadow rays, bounded recursive reflections, OBJ meshes, BVH acceleration and parallel sampling. M3 adds a client-specific directional sun, additive reflection, tile rendering, TCP worker/controller, task recovery and report output.

Distance-based attenuation and physically based global illumination are not implemented. Full conformity and interoperation depend on the class's final RFC, particularly parts 05–07. The licensing statement in section 3 refers to Blender Cycles, not this repository; no project licence has been selected.
