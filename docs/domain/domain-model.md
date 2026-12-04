# Domain model

## Mathematics

- Vector: 3D coordinates, arithmetic, dot product,
  cross product and normalisation.
- Ray: origin and direction, evaluated at parameter t.

## Geometry

- Shape: abstract intersection contract.
- Sphere: centre, radius and material.
- Plane: point, normal and material.
- Triangle: three vertices and material.
- Hit: intersection parameter, position, surface normal
  and shared material reference.

## Rendering

- Camera: generates pixel-centred rays and renders an image.
- Scene: owns shapes and a point light, and selects
  the nearest positive intersection.
- Light: position and RGB colour.
- Material: abstract shading strategy.
- FlatShader: returns a constant surface colour.
- LambertShader: calculates diffuse lighting using
  the surface normal and direction to the point light.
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

    Material <|-- FlatShader
    Material <|-- LambertShader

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

    Camera --> Scene
    Camera --> Ray
    Camera --> Image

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
and selects the nearest strictly positive parameter.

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

The renderer does not currently implement shadow rays,
distance-based light attenuation, recursive reflections
or distributed rendering.
