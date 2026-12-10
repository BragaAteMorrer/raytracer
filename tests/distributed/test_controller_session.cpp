#include <catch2/catch_test_macros.hpp>

#include <sstream>

#include "distributed/controller_session.h"
#include "distributed/fake_peer_link.h"
#include "distributed/protocol.h"
#include "distributed/tile_result.h"

namespace {
using namespace std::chrono_literals;
const TileScheduler::Clock::time_point t0{};

Image grey(int width, int height, double level) {
    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            image.setPixel(column, row, Colour(level, level, level));
        }
    }
    return image;
}

// A 4 x 2 image in two 2 x 2 tiles, a 10 s timeout.
struct Farm {
    TileScheduler scheduler{"demo", 4, 2, 2, 10s};
    TileCanvas canvas{4, 2};
    FakePeerLink link;
    std::ostringstream log;
    ControllerSession session{scheduler, canvas, link, log};

    // Connects peer, says hello and returns the job it is given.
    JobMessage join(PeerId peer, TileScheduler::Clock::time_point now = t0) {
        session.connected(peer);
        session.received(peer, encode(HelloMessage{"w" + std::to_string(peer)}));
        session.tick(now);
        return std::get<JobMessage>(link.takeMessages(peer).at(0));
    }
};
}

TEST_CASE("A worker that says hello is given a tile") {
    Farm farm;
    const JobMessage job = farm.join(1);
    REQUIRE(job.scene == "demo");
    REQUIRE(job.width == 2);
}

TEST_CASE("A worker that has not said hello is given nothing") {
    Farm farm;
    farm.session.connected(1);
    farm.session.tick(t0);
    REQUIRE(farm.link.takeMessages(1).empty());
}

TEST_CASE("A good result is painted and the worker gets the next tile") {
    Farm farm;
    const JobMessage first = farm.join(1);
    farm.session.received(1, encode(makeResult(first.id, grey(2, 2, 1.0))));
    farm.session.tick(t0);
    REQUIRE(farm.canvas.image().pixel(first.x, first.y).r() == 1.0);
    const auto next = farm.link.takeMessages(1);
    REQUIRE(std::get<JobMessage>(next.at(0)).id != first.id);
    REQUIRE_FALSE(farm.session.complete());
}

TEST_CASE("A result may arrive in pieces") {
    Farm farm;
    const JobMessage job = farm.join(1);
    const std::string bytes = encode(makeResult(job.id, grey(2, 2, 1.0)));
    farm.session.received(1, bytes.substr(0, 7));
    REQUIRE(farm.canvas.image().pixel(job.x, job.y).r() == 0.0);
    farm.session.received(1, bytes.substr(7));
    REQUIRE(farm.canvas.image().pixel(job.x, job.y).r() == 1.0);
}

TEST_CASE("The render is complete when every tile is in") {
    Farm farm;
    for (int i = 0; i < 2; ++i) {
        const JobMessage job = i == 0 ? farm.join(1)
                                      : std::get<JobMessage>(farm.link.takeMessages(1).at(0));
        farm.session.received(1, encode(makeResult(job.id, grey(2, 2, 0.5))));
        farm.session.tick(t0);
    }
    REQUIRE(farm.session.complete());
    REQUIRE(farm.session.tilesDone() == 2);
}

TEST_CASE("A damaged result is rejected, its worker dropped and the tile retried") {
    Farm farm;
    const JobMessage job = farm.join(1);
    ResultMessage bad = makeResult(job.id, grey(2, 2, 1.0));
    bad.pixels[0] ^= 0xff;
    farm.session.received(1, encode(bad));
    REQUIRE(farm.link.disconnected(1));
    REQUIRE(farm.session.rejected() == 1);
    REQUIRE(farm.canvas.image().pixel(job.x, job.y).r() == 0.0);
    REQUIRE(farm.join(2).id == job.id);
}

TEST_CASE("A worker that speaks another protocol is dropped") {
    Farm farm;
    farm.session.connected(1);
    farm.session.received(1, "GET / HTTP/1.1\r\n");
    REQUIRE(farm.link.disconnected(1));
}

TEST_CASE("A worker must say hello before anything else") {
    Farm farm;
    farm.session.connected(1);
    farm.session.received(1, encode(FailMessage{0, "?"}));
    REQUIRE(farm.link.disconnected(1));
}

TEST_CASE("A worker that fails its tile is dropped and the tile retried") {
    Farm farm;
    const JobMessage job = farm.join(1);
    farm.session.received(1, encode(FailMessage{job.id, "out of memory"}));
    REQUIRE(farm.link.disconnected(1));
    REQUIRE(farm.join(2).id == job.id);
}

TEST_CASE("A worker that hangs up gives its tile back") {
    Farm farm;
    const JobMessage job = farm.join(1);
    farm.session.disconnected(1);
    REQUIRE(farm.join(2).id == job.id);
}

TEST_CASE("A worker too slow with its tile is dropped and the tile retried") {
    Farm farm;
    const JobMessage job = farm.join(1);
    farm.session.tick(t0 + 5s);
    REQUIRE_FALSE(farm.link.disconnected(1));
    farm.session.tick(t0 + 11s);
    REQUIRE(farm.link.disconnected(1));
    REQUIRE(farm.join(2, t0 + 11s).id == job.id);
}
