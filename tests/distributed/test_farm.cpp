// A whole render farm on localhost: a controller, honest workers, and workers
// broken in the ways the client's gateway breaks them.
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <atomic>
#include <functional>
#include <optional>
#include <sstream>
#include <thread>
#include <vector>

#include "background/solid_background.h"
#include "distributed/controller.h"
#include "distributed/job_renderer.h"
#include "distributed/worker.h"
#include "render/centre_sampler.h"
#include "render/sequential_render.h"
#include "render/tracer.h"
#include "render/test_scenes.h"

namespace {
using namespace std::chrono_literals;

const Camera camera(Vector(0, 1.2, -6), Vector(0, 1.2, 0), Vector(0, 1, 0), 50);
constexpr int width = 48;
constexpr int height = 32;

// Connects, says hello and waits for a job; then misbehaves as told. Repeats
// until stop, as a broken worker that keeps reconnecting would.
void brokenWorker(std::uint16_t port, const std::atomic<bool>& stop,
                  const std::function<void(TcpStream&, const JobMessage&)>& misbehave) {
    while (!stop) {
        try {
            TcpStream stream = TcpStream::connect("127.0.0.1", port);
            stream.sendAll(encode(HelloMessage{"broken"}));
            MessageReader reader;
            std::array<char, 4096> buffer{};
            std::optional<Message> message;
            while (!message) {
                const std::size_t received = stream.receive(buffer.data(), buffer.size());
                if (received == 0) {
                    throw std::runtime_error("closed");
                }
                reader.feed(buffer.data(), received);
                message = reader.next();
            }
            misbehave(stream, std::get<JobMessage>(*message));
        } catch (const std::exception&) {
        }
        std::this_thread::sleep_for(20ms);
    }
}

// Blocks until the controller hangs up.
void waitForClose(TcpStream& stream) {
    std::array<char, 4096> buffer{};
    while (stream.receive(buffer.data(), buffer.size()) > 0) {
    }
}
}

TEST_CASE("The farm renders the same image as one machine despite broken workers") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0.44, 0.62, 0.85));
    const Tracer tracer(scene, sky);
    const SceneJobRenderer renderer("rich", tracer, camera, std::make_shared<CentreSampler>(), 2);
    const Image expected = SequentialRender().render(camera, tracer, width, height);

    TcpListener listener(0);
    const std::uint16_t port = listener.port();
    ControllerOptions options;
    options.scene = "rich";
    options.width = width;
    options.height = height;
    options.tileSize = 8;
    options.jobTimeout = 300ms;
    options.deadline = 30s;
    std::ostringstream log;
    // Destroyed before the workers are joined: closing its listener refuses
    // the workers that reconnect, so none waits forever.
    std::optional<Controller> controller;
    controller.emplace(std::move(listener), options, log);

    std::atomic<bool> stop{false};
    std::atomic<bool> stopWorkers{false};
    Image result(1, 1);
    std::thread control([&] { result = controller->run(stop); });

    std::vector<std::jthread> broken;
    // Flips a byte of every result.
    broken.emplace_back([&] {
        brokenWorker(port, stopWorkers, [&](TcpStream& stream, const JobMessage& job) {
            ResultMessage bad = makeResult(job.id, renderer.render(job));
            bad.pixels[0] ^= 0x55;
            stream.sendAll(encode(bad));
            waitForClose(stream);
        });
    });
    // Takes a tile and never answers.
    broken.emplace_back([&] {
        brokenWorker(port, stopWorkers,
                     [](TcpStream& stream, const JobMessage&) { waitForClose(stream); });
    });
    // Hangs up as soon as it has a tile.
    broken.emplace_back([&] {
        brokenWorker(port, stopWorkers, [](TcpStream&, const JobMessage&) {});
    });
    // Sends half a result, then hangs up.
    broken.emplace_back([&] {
        brokenWorker(port, stopWorkers, [&](TcpStream& stream, const JobMessage& job) {
            const std::string bytes = encode(makeResult(job.id, renderer.render(job)));
            stream.sendAll(bytes.substr(0, bytes.size() / 2));
        });
    });
    // Speaks another protocol.
    broken.emplace_back([&] {
        while (!stopWorkers) {
            try {
                TcpStream stream = TcpStream::connect("127.0.0.1", port);
                stream.sendAll("GET / HTTP/1.1\r\nHost: farm\r\n\r\n");
                waitForClose(stream);
            } catch (const std::exception&) {
            }
            std::this_thread::sleep_for(20ms);
        }
    });
    std::this_thread::sleep_for(200ms); // let the broken ones take tiles first

    std::ostringstream workerLog;
    const Worker honestA("honest-a", renderer, workerLog);
    const Worker honestB("honest-b", renderer, workerLog);
    std::jthread a([&] { honestA.run("127.0.0.1", port, stopWorkers, 20ms); });
    std::jthread b([&] { honestB.run("127.0.0.1", port, stopWorkers, 20ms); });

    control.join();
    stopWorkers = true;
    const bool complete = controller->complete();
    const int rejected = controller->rejected();
    controller.reset();
    INFO(log.str());
    REQUIRE(complete);
    REQUIRE(rejected >= 1);
    REQUIRE(toRgb8(result) == toRgb8(expected));
}

TEST_CASE("Without workers the controller stops at its deadline with a black image") {
    TcpListener listener(0);
    ControllerOptions options;
    options.scene = "rich";
    options.width = 4;
    options.height = 4;
    options.deadline = 150ms;
    std::ostringstream log;
    Controller controller(std::move(listener), options, log);
    std::atomic<bool> stop{false};
    const Image image = controller.run(stop);
    REQUIRE_FALSE(controller.complete());
    REQUIRE(controller.tilesDone() == 0);
    REQUIRE(image.pixel(0, 0).r() == 0.0);
}

TEST_CASE("A worker answers a job for a scene it does not know with FAIL") {
    const Scene scene = richScene();
    const SolidBackground sky(Colour(0, 0, 0));
    const Tracer tracer(scene, sky);
    const SceneJobRenderer renderer("rich", tracer, camera, std::make_shared<CentreSampler>(), 1);
    std::ostringstream workerLog;
    const Worker worker("w", renderer, workerLog);

    TcpListener listener(0);
    std::jthread serving([&] {
        TcpStream stream = TcpStream::connect("127.0.0.1", listener.port());
        worker.serve(stream);
    });
    std::optional<TcpStream> peer;
    while (!peer) {
        peer = listener.accept();
        std::this_thread::sleep_for(5ms);
    }
    peer->sendAll(encode(JobMessage{4, "other", 8, 8, 0, 0, 2, 2}) +
                  encode(JobMessage{5, "rich", 8, 8, 2, 2, 2, 2}));
    MessageReader reader;
    std::vector<Message> replies;
    std::array<char, 4096> buffer{};
    while (replies.size() < 3) {
        const std::size_t received = peer->receive(buffer.data(), buffer.size());
        REQUIRE(received > 0);
        reader.feed(buffer.data(), received);
        while (auto message = reader.next()) {
            replies.push_back(std::move(*message));
        }
    }
    peer.reset(); // the worker sees the close and returns

    REQUIRE(std::get<HelloMessage>(replies[0]).name == "w");
    REQUIRE(std::get<FailMessage>(replies[1]).id == 4);
    const auto& result = std::get<ResultMessage>(replies[2]);
    REQUIRE(result.id == 5);
    REQUIRE(intact(result));
}
