#include <exception>
#include <iostream>
#include <memory>

#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "output/png_saver.h"
#include "render/camera.h"

int main() {
    try {
        const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2);
        Scene scene(Vector(-1, 1, -1));
        scene.add(std::make_unique<Sphere>(
            Vector(0, 0, 9), 5, Material(Colour(1, 0, 0))));
        scene.add(std::make_unique<Plane>(
            Vector(0, -5, 0), Vector(0, 1, 0), Material(Colour(0.8, 0.8, 0.8))));

        PngSaver().save(camera.render(scene, 400, 300), "image.png");
        std::cout << "image.png\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
