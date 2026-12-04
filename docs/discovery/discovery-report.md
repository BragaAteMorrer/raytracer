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

The current implementation is a simple educational
ray tracer, not a complete physically based renderer.

It supports interchangeable flat and Lambert shading strategies and a point light. Shadow rays and distance-based light attenuation are not implemented.

Global illumination, recursive reflections and
distributed rendering are outside the current
implemented scope.
