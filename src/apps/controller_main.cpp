// raytracer_controller [--port P] [--width W] [--height H] [--tile T]
//                      [--timeout SECONDS] [--deadline SECONDS] [--out NAME]
// Listens for workers (forwarded by the farm's gateway), renders the demo
// scene with them and saves NAME.png and NAME.jpg (default "image"). The PNG
// is also saved every few seconds while rendering, and on Ctrl+C or SIGTERM,
// so an interrupted render still leaves what was done.
#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "distributed/controller.h"
#include "distributed/controller_session.h"
#include "distributed/tile_canvas.h"
#include "distributed/tile_scheduler.h"
#include "net/tcp_peer_server.h"
#ifdef RAYTRACER_HAS_JPEG
#include "output/jpeg_saver.h"
#endif
#include "output/png_saver.h"
#include "scenes/demo_view.h"

namespace {
std::atomic<bool> stopRequested{false};

// Writes next to the target, then renames, so a reader never sees half a file.
void savePng(const Image& image, const std::string& path) {
    const std::string partial = path + ".partial.png";
    PngSaver().save(image, partial);
    if (std::rename(partial.c_str(), path.c_str()) != 0) {
        throw std::runtime_error("Cannot write " + path);
    }
}

int positive(const std::string& option, const std::string& value) {
    const int number = std::stoi(value);
    if (number < 0) {
        throw std::invalid_argument(option + " must not be negative");
    }
    return number;
}

struct Options {
    int port = 7000;
    int width = demoWidth;
    int height = demoHeight;
    int tileSize = 32;
    std::chrono::seconds jobTimeout{30};
    RenderLimits limits{std::chrono::seconds(0), std::chrono::seconds(5)};
    std::string out = "image";
};

Options parseOptions(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];
        if (i + 1 >= argc) {
            throw std::invalid_argument("Missing value for " + option);
        }
        const std::string value = argv[++i];
        if (option == "--port") {
            options.port = positive(option, value);
        } else if (option == "--width") {
            options.width = positive(option, value);
        } else if (option == "--height") {
            options.height = positive(option, value);
        } else if (option == "--tile") {
            options.tileSize = positive(option, value);
        } else if (option == "--timeout") {
            options.jobTimeout = std::chrono::seconds(positive(option, value));
        } else if (option == "--deadline") {
            options.limits.deadline = std::chrono::seconds(positive(option, value));
        } else if (option == "--out") {
            options.out = value;
        } else {
            throw std::invalid_argument("Unknown option " + option);
        }
    }
    if (options.port > 65535) {
        throw std::invalid_argument("--port out of range");
    }
    return options;
}
}

int main(int argc, char** argv) {
    try {
        const Options options = parseOptions(argc, argv);
        const std::string png = options.out + ".png";
        const std::string jpg = options.out + ".jpg";
        std::signal(SIGINT, [](int) { stopRequested = true; });
        std::signal(SIGTERM, [](int) { stopRequested = true; });
        std::signal(SIGPIPE, SIG_IGN);

        // The composition root: the only place that picks concrete classes.
        TileScheduler scheduler("demo", options.width, options.height, options.tileSize,
                                options.jobTimeout);
        TileCanvas canvas(options.width, options.height);
        TcpPeerServer server(TcpListener(static_cast<std::uint16_t>(options.port)));
        ControllerSession session(scheduler, canvas, server, std::cerr);
        Controller controller(server, session, canvas, options.limits,
                              [] { return TileScheduler::Clock::now(); },
                              [&png](const Image& image) { savePng(image, png); }, std::cerr);
        std::cerr << "listening on port " << server.port() << std::endl;

        const bool complete = controller.run(stopRequested);
        savePng(canvas.image(), png);
        std::cout << png << '\n';
#ifdef RAYTRACER_HAS_JPEG
        JpegSaver().save(canvas.image(), jpg);
        std::cout << jpg << '\n';
#endif
        return complete ? 0 : 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
