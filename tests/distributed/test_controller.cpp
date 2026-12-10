#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <functional>
#include <sstream>
#include <vector>

#include "distributed/controller.h"
#include "distributed/fake_peer_link.h"
#include "distributed/protocol.h"
#include "distributed/tile_result.h"

namespace {
using namespace std::chrono_literals;
using Clock = TileScheduler::Clock;

// A transport whose every pump runs the next scripted step (or nothing).
class ScriptedServer final : public PeerServer {
public:
    std::vector<std::function<void(PeerEvents&)>> steps;
    int pumps = 0;
    bool closed = false;

    void pump(PeerEvents& events, std::chrono::milliseconds) override {
        if (pumps < static_cast<int>(steps.size())) {
            steps[pumps](events);
        }
        ++pumps;
    }
    void closeAll() override { closed = true; }
};

// Each call is one second after the last.
struct FakeClock {
    Clock::time_point time{};
    Clock::time_point operator()() { return time += 1s; }
};

// One 2 x 1 tile, a 100 s timeout.
struct Setup {
    TileScheduler scheduler{"demo", 2, 1, 2, 100s};
    TileCanvas canvas{2, 1};
    FakePeerLink link;
    std::ostringstream log;
    ControllerSession session{scheduler, canvas, link, log};
    ScriptedServer server;
    std::atomic<bool> stop{false};
};

Image white() {
    Image tile(2, 1);
    tile.setPixel(0, 0, Colour(1, 1, 1));
    tile.setPixel(1, 0, Colour(1, 1, 1));
    return tile;
}
}

TEST_CASE("The controller runs until every tile is in, then hangs up on everyone") {
    Setup s;
    s.server.steps = {
        [](PeerEvents& events) {
            events.connected(1);
            events.received(1, encode(HelloMessage{"w"}));
        },
        [&](PeerEvents& events) {
            const auto job = std::get<JobMessage>(s.link.takeMessages(1).at(0));
            events.received(1, encode(makeResult(job.id, white())));
        },
    };
    Controller controller(s.server, s.session, s.canvas, RenderLimits{}, FakeClock{}, {}, s.log);
    REQUIRE(controller.run(s.stop));
    REQUIRE(s.server.pumps == 2);
    REQUIRE(s.server.closed);
    REQUIRE(s.canvas.image().pixel(1, 0).r() == 1.0);
}

TEST_CASE("The controller gives up at its deadline") {
    Setup s;
    RenderLimits limits;
    limits.deadline = 5s;
    Controller controller(s.server, s.session, s.canvas, limits, FakeClock{}, {}, s.log);
    REQUIRE_FALSE(controller.run(s.stop));
    REQUIRE(s.server.pumps >= 3);
    REQUIRE(s.server.pumps <= 5);
    REQUIRE(s.server.closed);
}

TEST_CASE("The controller stops when asked") {
    Setup s;
    s.server.steps = {[](PeerEvents&) {}, [&](PeerEvents&) { s.stop = true; }};
    Controller controller(s.server, s.session, s.canvas, RenderLimits{}, FakeClock{}, {}, s.log);
    REQUIRE_FALSE(controller.run(s.stop));
    REQUIRE(s.server.pumps == 2);
}

TEST_CASE("The controller hands out snapshots of the canvas while rendering") {
    Setup s;
    RenderLimits limits;
    limits.deadline = 10s;
    limits.snapshotInterval = 3s;
    int snapshots = 0;
    Controller controller(s.server, s.session, s.canvas, limits, FakeClock{},
                          [&](const Image& image) {
                              REQUIRE(&image == &s.canvas.image());
                              ++snapshots;
                          },
                          s.log);
    controller.run(s.stop);
    REQUIRE(snapshots >= 2);
    REQUIRE(snapshots <= 3);
}
