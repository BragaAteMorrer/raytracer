#include "material/lambert_shader.h"
#include "material/reflective_material.h"
#include <exception>
#include <iostream>
#include <memory>

#include "geometry/plane.h"
#include "geometry/triangle.h"
#include "output/jpeg_saver.h"
#include "geometry/sphere.h"
#include "output/png_saver.h"
#include "render/camera.h"
#include "render/grid_sampler.h"
#include "render/parallel_render.h"
#include "render/tracer.h"
#include "background/solid_background.h"

int main() {
    try {
        // Eye 1.2 up, looking level (horizon mid-image), 50 degree vertical view.
        const Camera camera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), Vector(0, 1, 0), 50);
        Scene scene(Light(Vector(-10, 10, -10), Colour(1, 1, 1)));
        scene.setAmbient(Colour(0.08, 0.08, 0.08));
        scene.add(std::make_unique<Sphere>(
            Vector(0, 0, 9), 5, std::make_shared<LambertShader>(Colour(1, 0, 0))));
        scene.add(std::make_unique<Plane>(
            Vector(0, -5, 0), Vector(0, 1, 0),
            std::make_shared<ReflectiveMaterial>(
                std::make_shared<LambertShader>(Colour(0.6, 0.6, 0.6)), 0.4)));

        scene.add(std::make_unique<Triangle>(
            Vector(5,-3,8), Vector(5,4,8), Vector(9,-3,8), std::make_shared<LambertShader>(Colour(0.1,0.5,1))));
        const SolidBackground sky(Colour(0.44, 0.62, 0.85));
        const Image image = ParallelRender(ParallelRender::hardwareThreads(), std::make_shared<GridSampler>(2))
                                .render(camera, Tracer(scene, sky), 640, 360);
        PngSaver().save(image, "image.png");
        JpegSaver().save(image, "image.jpg");
        std::cout << "image.png\nimage.jpg\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
