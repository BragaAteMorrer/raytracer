#include <catch2/catch_test_macros.hpp>

#include <set>
#include <stdexcept>

#include "distributed/tile_result.h"
#include "distributed/tile_scheduler.h"

namespace {
using namespace std::chrono_literals;
using Clock = TileScheduler::Clock;
using Verdict = TileScheduler::Verdict;
const Clock::time_point t0{};

// A tile of one flat colour, as a worker would send it for job.
ResultMessage resultFor(const JobMessage& job, double grey = 0.5) {
    Image tile(job.width, job.height);
    for (int row = 0; row < job.height; ++row) {
        for (int column = 0; column < job.width; ++column) {
            tile.setPixel(column, row, Colour(grey, grey, grey));
        }
    }
    return makeResult(job.id, tile);
}
}

TEST_CASE("Tiles cover the image once, smaller at the edges") {
    TileScheduler scheduler("demo", 10, 7, 4, 1s);
    REQUIRE(scheduler.total() == 6);
    long long area = 0;
    std::set<int> ids;
    for (int worker = 0; worker < 6; ++worker) {
        const auto job = scheduler.assign(worker, t0);
        REQUIRE(job.has_value());
        REQUIRE(job->scene == "demo");
        REQUIRE(job->imageWidth == 10);
        REQUIRE(job->imageHeight == 7);
        REQUIRE(job->x + job->width <= 10);
        REQUIRE(job->y + job->height <= 7);
        area += static_cast<long long>(job->width) * job->height;
        ids.insert(job->id);
    }
    REQUIRE(area == 70);
    REQUIRE(ids.size() == 6);
}

TEST_CASE("Accepted results fill the image until it is done") {
    TileScheduler scheduler("demo", 4, 4, 2, 1s);
    while (!scheduler.done()) {
        const auto job = scheduler.assign(1, t0);
        REQUIRE(job.has_value());
        REQUIRE(scheduler.accept(1, resultFor(*job, 1.0)) == Verdict::Accepted);
    }
    REQUIRE(scheduler.remaining() == 0);
    REQUIRE_FALSE(scheduler.assign(1, t0).has_value());
}

TEST_CASE("A worker has one tile at a time") {
    TileScheduler scheduler("demo", 4, 4, 2, 1s);
    REQUIRE(scheduler.assign(1, t0).has_value());
    REQUIRE_FALSE(scheduler.assign(1, t0).has_value());
}

TEST_CASE("A lost worker's tile goes to the next worker") {
    TileScheduler scheduler("demo", 4, 2, 2, 1s);
    const auto first = scheduler.assign(1, t0);
    scheduler.release(1);
    const auto again = scheduler.assign(2, t0);
    REQUIRE(again->id == first->id);
}

TEST_CASE("A tile held past the timeout is given back and its worker named") {
    TileScheduler scheduler("demo", 4, 2, 2, 10s);
    const auto slow = scheduler.assign(1, t0);
    const auto other = scheduler.assign(2, t0 + 5s);
    REQUIRE(scheduler.expire(t0 + 10s).empty());
    REQUIRE(scheduler.expire(t0 + 11s) == std::vector<TileScheduler::WorkerId>{1});
    REQUIRE(scheduler.assign(3, t0 + 11s)->id == slow->id);
    REQUIRE(scheduler.accept(2, resultFor(*other)) == Verdict::Accepted);
    // A late result from the dropped worker is not taken.
    REQUIRE(scheduler.accept(1, resultFor(*slow)) == Verdict::Rejected);
}

TEST_CASE("Damaged, resized or mislabelled results are refused and the tile retried") {
    TileScheduler scheduler("demo", 4, 2, 2, 1s);
    const auto job = scheduler.assign(1, t0);

    ResultMessage corrupt = resultFor(*job);
    corrupt.pixels[0] ^= 0xff;
    REQUIRE(scheduler.accept(1, corrupt) == Verdict::Rejected);
    REQUIRE(scheduler.remaining() == 2);
    REQUIRE(scheduler.assign(2, t0)->id == job->id);

    Image wrongSize(1, 1);
    wrongSize.setPixel(0, 0, Colour(1, 1, 1));
    REQUIRE(scheduler.accept(2, makeResult(job->id, wrongSize)) == Verdict::Rejected);

    const auto retried = scheduler.assign(3, t0);
    REQUIRE(retried->id == job->id);
    ResultMessage mislabelled = resultFor(*retried);
    mislabelled.id = retried->id + 1;
    REQUIRE(scheduler.accept(3, mislabelled) == Verdict::Rejected);

    REQUIRE(scheduler.accept(99, resultFor(*job)) == Verdict::Rejected); // never given a job
}

TEST_CASE("Idle workers copy a tile in flight and the first valid copy wins") {
    TileScheduler scheduler("demo", 2, 2, 2, 1s);
    const auto original = scheduler.assign(1, t0);
    const auto copy = scheduler.assign(2, t0 + 1ms);
    REQUIRE(copy->id == original->id);

    REQUIRE(scheduler.accept(2, resultFor(*copy, 0.2)) == Verdict::Accepted);
    REQUIRE(scheduler.done());
    // The slow original is not counted twice: the caller must not paint it.
    REQUIRE(scheduler.accept(1, resultFor(*original, 0.9)) == Verdict::AlreadyDone);
    REQUIRE(scheduler.remaining() == 0);
}

TEST_CASE("A copied tile is not retried while another worker still holds it") {
    TileScheduler scheduler("demo", 2, 2, 2, 1s);
    scheduler.assign(1, t0);
    scheduler.assign(2, t0);
    scheduler.release(1);
    // Worker 2 still has it; a new worker gets a copy, not a fresh queue entry.
    REQUIRE(scheduler.assign(3, t0).has_value());
    scheduler.release(2);
    scheduler.release(3);
    REQUIRE(scheduler.assign(4, t0).has_value());
    REQUIRE(scheduler.remaining() == 1);
}

TEST_CASE("A scheduler needs sensible sizes") {
    REQUIRE_THROWS_AS(TileScheduler("demo", 0, 1, 1, 1s), std::invalid_argument);
    REQUIRE_THROWS_AS(TileScheduler("demo", 1, 1, 0, 1s), std::invalid_argument);
    REQUIRE_THROWS_AS(TileScheduler("", 1, 1, 1, 1s), std::invalid_argument);
    REQUIRE_THROWS_AS(TileScheduler("demo", 1, 1, 1, 0s), std::invalid_argument);
}

TEST_CASE("A job can be looked up by its id to place its tile") {
    TileScheduler scheduler("demo", 10, 7, 4, 1s);
    const auto given = scheduler.assign(1, t0);
    const JobMessage& found = scheduler.job(given->id);
    REQUIRE(found.x == given->x);
    REQUIRE(found.y == given->y);
    REQUIRE(found.width == given->width);
    REQUIRE_THROWS_AS(scheduler.job(scheduler.total()), std::out_of_range);
}
