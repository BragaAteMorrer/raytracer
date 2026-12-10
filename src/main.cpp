#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "background/solid_background.h"
#include "distributed/scene.h"
#include "mesh/obj_mesh_loader.h"
#include "output/jpeg_saver.h"
#include "output/png_saver.h"
#include "render/camera.h"
#include "render/grid_sampler.h"
#include "render/parallel_render.h"
#include "render/tracer.h"
#include "scenes/demo_scene.h"

int main(int argc, char** argv) {
    try {
        if (argc != 1) {
            if (argc != 4 || std::string(argv[1]) != "--scene") {
                std::cerr << "Usage: raytracer [--scene scene.json output.png]\\n";
                return 2;
            }
            const auto bundle = distributed::readBundle(argv[2]);
            const auto scene = distributed::loadScene(bundle.scene, bundle.assets);
            distributed::writeRgbPng(argv[3], distributed::renderTile(scene, {0, 0, scene.width, scene.height}), scene.width, scene.height);
            return 0;
        }
        const char* monkeyPath = "assets/suzanne.obj";
        std::ifstream monkey(monkeyPath);
        if (!monkey) {
            throw std::runtime_error(std::string("Cannot open ") + monkeyPath +
                                     ": export it from Blender as the README describes");
        }
        const Scene scene = buildDemoScene(ObjMeshLoader(), monkey);
        const SolidBackground sky(Colour(0.44, 0.62, 0.85));

        // Eye 1.2 up, looking level (horizon mid-image), 50 degree vertical view.
        const Camera camera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), Vector(0, 1, 0), 50);
        const ParallelRender renderer(ParallelRender::hardwareThreads(),
                                      std::make_shared<GridSampler>(2));
        const Image image = renderer.render(camera, Tracer(scene, sky), 1920, 1080);

        PngSaver().save(image, "image.png");
        JpegSaver().save(image, "image.jpg");
        std::cout << "image.png\nimage.jpg\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
