#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include "background/solid_background.h"
#include "mesh/obj_mesh_loader.h"
#include "output/jpeg_saver.h"
#include "output/png_saver.h"
#include "render/parallel_render.h"
#include "render/tracer.h"
#include "scenes/demo_scene.h"
#include "scenes/demo_view.h"

int main() {
    try {
        const char* monkeyPath = "assets/suzanne.obj";
        std::ifstream monkey(monkeyPath);
        if (!monkey) {
            throw std::runtime_error(std::string("Cannot open ") + monkeyPath +
                                     ": export it from Blender as the README describes");
        }
        const Scene scene = buildDemoScene(ObjMeshLoader(), monkey);
        const SolidBackground sky = demoSky();

        const ParallelRender renderer(ParallelRender::hardwareThreads(), demoSampler());
        const Image image =
            renderer.render(demoCamera(), Tracer(scene, sky), demoWidth, demoHeight);

        PngSaver().save(image, "image.png");
        JpegSaver().save(image, "image.jpg");
        std::cout << "image.png\nimage.jpg\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
