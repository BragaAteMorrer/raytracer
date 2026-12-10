# Domain model

## Mathematics

- Vector: 3D coordinates, arithmetic, dot product,
  cross product and normalisation.
- Ray: origin, direction and exclusive intersection lower bound, evaluated at parameter t.

## Geometry

- Shape: abstract intersection contract.
- Sphere: centre, radius and material.
- Plane: point, normal and material.
- Triangle: three vertices and material.
- Hit: intersection parameter, position, surface normal
  and shared material reference.

## Rendering

- Camera: generates pixel-centred rays; render strategies produce images.
- Scene: owns shapes and local lights, and selects the nearest valid intersection.
- Light: position and RGB colour.
- Material: abstract shading strategy.
- FlatShader: returns a constant surface colour.
- LambertShader: calculates diffuse lighting using
  the surface normal and direction to the point light.
- Tracer: follows rays, provides shading context, tests occlusion and bounds reflection depth.
- ReflectiveMaterial: local weighted reflective shading; ClientMaterial: RFC draft additive reflection and directional sun.
- Mesh / ObjMeshLoader: triangulated OBJ geometry accelerated by a BVH.
- Colour: RGB components.
- Image: rectangular RGB pixel grid.

## Output

- ImageSaver: abstract image encoding contract.
- PngSaver: lossless PNG encoding through LodePNG.
- JpegSaver: lossy JPEG encoding through libjpeg.

## Class diagram

```mermaid
classDiagram
    class Shape {
        <<abstract>>
    }
    class Material {
        <<abstract>>
    }
    class ImageSaver {
        <<abstract>>
    }

    Shape <|-- Sphere
    Shape <|-- Plane
    Shape <|-- Triangle
    Shape <|-- Mesh

    Material <|-- FlatShader
    Material <|-- LambertShader
    Material <|-- ReflectiveMaterial
    Material <|-- ClientMaterial

    ImageSaver <|-- PngSaver
    ImageSaver <|-- JpegSaver

    Scene *-- Shape
    Scene *-- Light
    Scene --> Hit
    Shape --> Hit
    Shape --> Material
    Hit --> Material
    Hit *-- Vector

    Material --> Colour
    Material --> Hit
    Material --> Light

    Light *-- Vector
    Light *-- Colour

    Tracer --> Scene
    Tracer --> Material
    Tracer --> Background
    RenderStrategy --> Camera
    RenderStrategy --> Tracer
    Camera --> Ray
    RenderStrategy --> Image

    Ray *-- Vector
    Image *-- Colour
    ImageSaver --> Image
```

## Architectural principles

The Shape interface allows new geometric objects to
be introduced without rewriting scene traversal.

The Material interface implements the Strategy pattern,
allowing interchangeable shading algorithms.

The ImageSaver interface isolates image encoding from
the rendering process.

These extension points support the Open/Closed Principle.

## Intersection semantics

The ray parameter t represents geometric distance only
when the ray direction has unit length.

The scene compares intersections along the same ray
and selects the nearest parameter greater than the ray's exclusive lower bound.

## Ownership

Scene owns its shapes through unique_ptr.

Shapes and intersection results share immutable
materials through shared_ptr<const Material>.

## M2 extensions

Triangle and JpegSaver extend the existing interfaces.

Subsequent architectural compliance changes introduce
polymorphic shaders, point lighting and LodePNG.

These changes are recorded separately in Git history.

## Limitations

Shadow rays and depth-limited recursive reflections are implemented in the local renderer. The M3 integration implements a TCP render farm, global-coordinate tiles and client-specific shading. Distance-based light attenuation and physically based global illumination are outside its scope. Final cross-group interoperability, heartbeat policy and RFC acceptance remain to be validated.

## M3 distributed model

```mermaid
classDiagram
    Controller --> Bundle : validates and sends
    Controller --> Scheduler : assigns and recovers
    Controller --> RunReport : writes
    Controller --> Connection : TCP
    Worker --> Connection : TCP
    Worker --> LoadedScene : receives in memory
    Worker --> Tile : renders
    LoadedScene --> Scene
    LoadedScene --> Camera
    Scheduler --> Assignment
    Scheduler --> Tile
    Scheduler --> RunReport : execution history
    Connection --> FrameReader
```

A worker owns no scene files. The controller reads the scene and model assets, sends a bundle, assigns non-overlapping tiles and collects final RGB bytes. The scheduler records every assignment attempt and requeues lost work. The report records worker sessions, tasks, outcomes and controller-clock timings.
