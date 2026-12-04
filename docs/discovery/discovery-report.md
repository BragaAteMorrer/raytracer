# Discovery report — reconstruction draft

## Problem and requirements
The course brief describes a technically challenging C++ raytracer project, with domain research, client needs extraction and domain modelling. The first client messages explicitly request a cross-platform compilation workflow, an executable Hello World and a testing framework suitable for TDD. Later messages request vectors, rays, shapes, camera, RGB image storage, a PNG output adapter and lighting. The 23 November announcement introduces changing requirements to assess extensibility.

## Client interview
Source: Discord messages from 16–23 November 2026 supplied by the student. The actual 16 November interview recording and board notes are not available in this reconstruction. Client answers, production performance targets, budget and exact licensing constraints must be checked by the student; no interview dialogue is invented.

## State of the art — candidates for research
- Pixar RenderMan: production renderer; investigate commercial and non-commercial licensing and integration.
- Blender Cycles: path-tracing renderer; investigate its standalone interface and licence.
- pbrt: educational and research renderer with an accompanying book; investigate its architecture and licence.
References for verification: https://renderman.pixar.com/ ; https://www.blender.org/features/rendering/ ; https://pbr-book.org/ . Prices and versions are not verified here.

## Ray tracing and domain
A camera sends a ray through a pixel centre. The renderer tests each shape for intersections and keeps the nearest positive ray parameter. A surface normal and light direction determine diffuse brightness via the clamped dot product. The RGB image is independent from its encoding.

## C++ and engineering
Headers expose interfaces; .cpp files implement behaviour. Const references avoid unnecessary copies; virtual functions permit interchangeable shapes and output adapters; RAII and unique_ptr express ownership. CMake configures targets, CTest executes tests, Catch2 expresses test cases. ADRs describe decisions and trade-offs.

## Open questions
Confirm the client interview, exact performance targets, scene dimensions and output requirements, licence, approved ADRs and the official milestone grading checklist. Validate this draft against the course material before use.
