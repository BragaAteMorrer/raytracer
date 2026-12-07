#include <exception>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include "background/solid_background.h"
#include "mesh/obj_mesh_loader.h"
#include "output/jpeg_saver.h"
#include "output/png_saver.h"
#include "render/camera.h"
#include "render/grid_sampler.h"
#include "render/parallel_render.h"
#include "render/tracer.h"
#include "scenes/demo_scene.h"

int main() {
    try {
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
