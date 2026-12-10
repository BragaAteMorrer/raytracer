// raytracer_worker [HOST [PORT [NAME]]]
// Connects to the farm's gateway (default: $GATEWAY_HOST or localhost,
// $GATEWAY_PORT or 7000) and renders tiles for every controller, forever.
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <unistd.h>

#include "distributed/job_renderer.h"
#include "distributed/worker.h"
#include "net/tcp.h"
#include "mesh/obj_mesh_loader.h"
#include "render/parallel_render.h"
#include "render/tracer.h"
#include "scenes/demo_scene.h"
#include "scenes/demo_view.h"

namespace {
std::atomic<bool> stopRequested{false};

std::string fromEnvironment(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return value != nullptr && *value != '\0' ? value : fallback;
}

std::uint16_t parsePort(const std::string& text) {
    const int port = std::stoi(text);
    if (port < 1 || port > 65535) {
        throw std::invalid_argument("Port out of range: " + text);
    }
    return static_cast<std::uint16_t>(port);
}

std::string defaultName() {
    char host[64] = {};
    ::gethostname(host, sizeof host - 1);
    std::string name = std::string(host[0] != '\0' ? host : "worker") + "-" +
                       std::to_string(::getpid());
    for (char& c : name) {
        if (c == ' ') {
            c = '_';
        }
    }
    return name;
}
}

int main(int argc, char** argv) {
    try {
        const std::string host = argc > 1 ? argv[1] : fromEnvironment("GATEWAY_HOST", "localhost");
        const std::uint16_t port =
            parsePort(argc > 2 ? argv[2] : fromEnvironment("GATEWAY_PORT", "7000"));
        const std::string name = argc > 3 ? argv[3] : fromEnvironment("WORKER_NAME", defaultName());

        const char* monkeyPath = "assets/suzanne.obj";
        std::ifstream monkey(monkeyPath);
        if (!monkey) {
            throw std::runtime_error(std::string("Cannot open ") + monkeyPath +
                                     ": run the worker from the project root");
        }
        const Scene scene = buildDemoScene(ObjMeshLoader(), monkey);
        const SolidBackground sky = demoSky();
        const Tracer tracer(scene, sky);
        const SceneJobRenderer renderer("demo", tracer, demoCamera(), demoSampler(),
                                        ParallelRender::hardwareThreads());

        std::signal(SIGINT, [](int) { stopRequested = true; });
        std::signal(SIGTERM, [](int) { stopRequested = true; });
        std::cerr << "worker " << name << " for " << host << ':' << port << std::endl;
        TcpConnector gateway(host, port);
        Worker(name, renderer, std::cerr)
            .run(gateway, stopRequested, std::chrono::milliseconds(1000));
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
