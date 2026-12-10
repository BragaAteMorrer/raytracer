#pragma once

#include <chrono>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "distributed/messages.h"

// Which worker renders which tile, and what to do when workers fail. It does
// no I/O and reads no clock: the caller passes the time, so it is tested alone.
//
// A worker has at most one tile at a time. A tile is given back when its
// worker is lost or too slow. When every tile not yet done is in flight, an
// idle worker gets a copy of one so a single slow worker cannot hold up the
// end; the first valid result wins and later copies are ignored.
//
// It only decides who does what: putting accepted tiles into the image is
// TileCanvas's job.
class TileScheduler {
public:
    using Clock = std::chrono::steady_clock;
    using WorkerId = int;

    enum class Verdict {
        Accepted,    // new pixels: the caller should paint them
        AlreadyDone, // a valid copy of a tile already done: ignore it
        Rejected,    // damaged, mislabelled, wrong size or not this worker's
    };

    // Cuts a width x height image into tileSize squares (smaller at the right
    // and bottom edges), in reading order. Throws std::invalid_argument if a
    // size is less than 1, the scene name is empty or timeout is not positive.
    TileScheduler(std::string scene, int width, int height, int tileSize,
                  Clock::duration timeout);

    // The next job for an idle worker, or nothing if it already has one or
    // nothing is left to do.
    std::optional<JobMessage> assign(WorkerId worker, Clock::time_point now);

    // Judges a result; the worker is idle afterwards whatever the verdict.
    // A rejected result's tile is queued again.
    Verdict accept(WorkerId worker, const ResultMessage& result);

    // The job with this id. Throws std::out_of_range for an unknown id.
    const JobMessage& job(int id) const { return _jobs.at(static_cast<std::size_t>(id)); }

    // The worker is gone or gave up: its tile can go to someone else.
    void release(WorkerId worker);

    // Gives back the tiles of workers that have held them longer than the
    // timeout, and returns those workers so the caller can drop them.
    std::vector<WorkerId> expire(Clock::time_point now);

    bool done() const { return _remaining == 0; }
    int total() const { return static_cast<int>(_jobs.size()); }
    int remaining() const { return _remaining; }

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
};
