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
#include "distributed/controller_session.h"
#include "distributed/message_reader.h"
#include "distributed/pixel_codec.h"
#include "distributed/protocol.h"
#include "distributed/tile_result.h"
#include "distributed/job_renderer.h"
#include "distributed/worker.h"
#include "net/tcp_peer_server.h"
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
            stream.send(encode(HelloMessage{"broken"}));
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

    TileScheduler scheduler("rich", width, height, 8, 300ms);
    TileCanvas canvas(width, height);
    std::ostringstream log;
    // Destroyed before the workers are joined: closing its listener refuses
    // the workers that reconnect, so none waits forever.
    std::optional<TcpPeerServer> server;
    server.emplace(TcpListener(0));
    const std::uint16_t port = server->port();
    ControllerSession session(scheduler, canvas, *server, log);
    RenderLimits limits;
    limits.deadline = 30s;
    Controller controller(*server, session, canvas, limits,
                          [] { return TileScheduler::Clock::now(); }, {}, log);

    std::atomic<bool> stop{false};
    std::atomic<bool> stopWorkers{false};
    bool complete = false;
    std::thread control([&] { complete = controller.run(stop); });

    std::vector<std::jthread> broken;
    // Flips a byte of every result.
    broken.emplace_back([&] {
        brokenWorker(port, stopWorkers, [&](TcpStream& stream, const JobMessage& job) {
            ResultMessage bad = makeResult(job.id, renderer.render(job));
            bad.pixels[0] ^= 0x55;
            stream.send(encode(bad));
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
            stream.send(bytes.substr(0, bytes.size() / 2));
        });
    });
    // Speaks another protocol.
    broken.emplace_back([&] {
        while (!stopWorkers) {
            try {
                TcpStream stream = TcpStream::connect("127.0.0.1", port);
                stream.send("GET / HTTP/1.1\r\nHost: farm\r\n\r\n");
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
    TcpConnector connectorA("127.0.0.1", port);
    TcpConnector connectorB("127.0.0.1", port);
    std::jthread a([&] { honestA.run(connectorA, stopWorkers, 20ms); });
    std::jthread b([&] { honestB.run(connectorB, stopWorkers, 20ms); });

    control.join();
    stopWorkers = true;
    const int rejected = session.rejected();
    server.reset();
    INFO(log.str());
    REQUIRE(complete);
    REQUIRE(rejected >= 1);
    REQUIRE(toRgb8(canvas.image()) == toRgb8(expected));
}
