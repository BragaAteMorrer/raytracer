#pragma once

#include <chrono>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "distributed/messages.h"
#include "distributed/pixel_codec.h"
#include "distributed/tile_result.h"
#include "image/image.h"

// Which worker renders which tile, and what to do when workers fail. It does
// no I/O and reads no clock: the caller passes the time, so it is tested alone.
//
// A worker has at most one tile at a time. A tile is given back when its
// worker is lost or too slow. When every tile not yet done is in flight, an
// idle worker gets a copy of one so a single slow worker cannot hold up the
// end; the first valid result wins and later copies are ignored.
class TileScheduler {
public:
    using Clock = std::chrono::steady_clock;
    using WorkerId = int;

    // Cuts a width x height image into tileSize squares (smaller at the right
    // and bottom edges), in reading order. Throws std::invalid_argument if a
    // size is less than 1, the scene name is empty or timeout is not positive.
    TileScheduler(std::string scene, int width, int height, int tileSize,
                  Clock::duration timeout);

    // The next job for an idle worker, or nothing if it already has one or
    // nothing is left to do.
    std::optional<JobMessage> assign(WorkerId worker, Clock::time_point now);

    // Takes a result into the image. False, and nothing changes, unless it is
    // intact, for a known job of the right size, that this worker was given.
    // The worker is idle afterwards either way. A valid copy of a tile that is
    // already done is not an error: it returns true and is ignored.
    bool accept(WorkerId worker, const ResultMessage& result);

    // The worker is gone or gave up: its tile can go to someone else.
    void release(WorkerId worker);

    // Gives back the tiles of workers that have held them longer than the
    // timeout, and returns those workers so the caller can drop them.
    std::vector<WorkerId> expire(Clock::time_point now);

    bool done() const { return _remaining == 0; }
    int total() const { return static_cast<int>(_jobs.size()); }
    int remaining() const { return _remaining; }
    // Tiles not done yet are black.
    const Image& image() const { return _image; }

private:
    struct Assignment {
        int job;
        Clock::time_point started;
    };

    int holders(int job) const;
    void requeue(int job);

    std::string _scene;
    Clock::duration _timeout;
    std::vector<JobMessage> _jobs; // a job's id is its index
    std::vector<bool> _done;
    std::deque<int> _pending;
    std::map<WorkerId, Assignment> _assignments;
    int _remaining;
    Image _image;
};
