#include "material/lambert_shader.h"
#include <exception>
#include <iostream>
#include <memory>

#include "geometry/plane.h"
#include "geometry/triangle.h"
#include "output/jpeg_saver.h"
#include "geometry/sphere.h"
#include "output/png_saver.h"
#include "render/camera.h"
#include "scene/scene_loader.h"
#include <string>

int main(int argc, char** argv) {
    try {
        if (argc != 1) {
            if (argc != 4 || std::string(argv[1]) != "--scene") {
                std::cerr << "Usage: raytracer [--scene scene.json output.png]\n";
                return 2;
            }
            auto loaded = loadScene(argv[2]);
            PngSaver().save(loaded.camera.render(loaded.scene, loaded.width, loaded.height), argv[3]);
            return 0;
        }
        const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2);
        Scene scene(Light(Vector(-10, 10, -10), Colour(1, 1, 1)));
        scene.add(std::make_unique<Sphere>(
            Vector(0, 0, 9), 5, std::make_shared<LambertShader>(Colour(1, 0, 0))));
        scene.add(std::make_unique<Plane>(
            Vector(0, -5, 0), Vector(0, 1, 0), std::make_shared<LambertShader>(Colour(0.8, 0.8, 0.8))));

        scene.add(std::make_unique<Triangle>(
            Vector(5,-3,8), Vector(5,4,8), Vector(9,-3,8), std::make_shared<LambertShader>(Colour(0.1,0.5,1))));
        const Image image = camera.render(scene, 400, 300);
        PngSaver().save(image, "image.png");
        JpegSaver().save(image, "image.jpg");
        std::cout << "image.png\nimage.jpg\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
