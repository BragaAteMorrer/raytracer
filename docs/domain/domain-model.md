# Domain model
- Vector: 3D coordinates, arithmetic, dot product and normalisation.
- Ray: origin and direction; evaluates origin + t * direction.
- Shape: polymorphic intersection contract; Sphere and Plane implement it.
- Hit: positive parameter t, position, unit normal, material.
- Scene: owns shapes and returns the nearest hit; stores a directional light vector.
- Material: diffuse RGB colour and Lambert shading; currently a concrete value type, not a fully extensible shader hierarchy.
- Camera: constructs pixel-centred rays along positive Z and renders an Image.
- Image: rectangular RGB pixel grid (top-left origin).
- ImageSaver: output interface; PngSaver encodes the image without coupling the renderer to file formats.

A ray parameter t is a geometric distance only if its direction has unit length. The scene compares t along the same ray, so non-unit directions are supported.

M2 adds Triangle (three vertices, winding-defined unit normal) and JpegSaver (RGB to lossy JPEG). Camera, Scene, Shape and ImageSaver contracts remain unchanged.

## Class diagram

```mermaid
classDiagram
    Shape <|-- Sphere
    Shape <|-- Plane
    Shape <|-- Triangle
    ImageSaver <|-- PngSaver
    ImageSaver <|-- JpegSaver
    Scene *-- Shape
    Scene --> Hit
    Shape --> Hit
    Hit *-- Material
    Hit --> Vector
    Material --> Colour
    Camera --> Scene
    Camera --> Ray
    Camera --> Image
    Ray *-- Vector
    Image *-- Colour
    ImageSaver --> Image
```
