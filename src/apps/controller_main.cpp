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
#include "output/jpeg_saver.h"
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
}

int main(int argc, char** argv) {
    try {
        ControllerOptions options;
        options.width = demoWidth;
        options.height = demoHeight;
        options.snapshotInterval = std::chrono::seconds(5);
        int port = 7000;
        std::string out = "image";
        for (int i = 1; i < argc; ++i) {
            const std::string option = argv[i];
            if (i + 1 >= argc) {
                throw std::invalid_argument("Missing value for " + option);
            }
            const std::string value = argv[++i];
            if (option == "--port") {
                port = positive(option, value);
            } else if (option == "--width") {
                options.width = positive(option, value);
            } else if (option == "--height") {
                options.height = positive(option, value);
            } else if (option == "--tile") {
                options.tileSize = positive(option, value);
            } else if (option == "--timeout") {
                options.jobTimeout = std::chrono::seconds(positive(option, value));
            } else if (option == "--deadline") {
                options.deadline = std::chrono::seconds(positive(option, value));
            } else if (option == "--out") {
                out = value;
            } else {
                throw std::invalid_argument("Unknown option " + option);
            }
        }
        if (port > 65535) {
            throw std::invalid_argument("--port out of range");
        }

        const std::string png = out + ".png";
        const std::string jpg = out + ".jpg";
        std::signal(SIGINT, [](int) { stopRequested = true; });
        std::signal(SIGTERM, [](int) { stopRequested = true; });
        std::signal(SIGPIPE, SIG_IGN);

        Controller controller(TcpListener(static_cast<std::uint16_t>(port)), options, std::cerr,
                              [&png](const Image& image) { savePng(image, png); });
        const Image image = controller.run(stopRequested);
        savePng(image, png);
        JpegSaver().save(image, jpg);
        std::cout << png << '\n' << jpg << '\n';
        return controller.complete() ? 0 : 2;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
