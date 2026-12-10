#include "distributed/tile_scheduler.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

TileScheduler::TileScheduler(std::string scene, int width, int height, int tileSize,
                             Clock::duration timeout)
    : _scene(std::move(scene)), _timeout(timeout), _remaining(0),
      _image(std::max(width, 1), std::max(height, 1)) {
    if (width < 1 || height < 1 || tileSize < 1) {
        throw std::invalid_argument("Image and tile sizes must be at least 1");
    }
    if (_scene.empty()) {
        throw std::invalid_argument("A render needs a scene name");
    }
    if (timeout <= Clock::duration::zero()) {
        throw std::invalid_argument("The job timeout must be positive");
    }
    for (int y = 0; y < height; y += tileSize) {
        for (int x = 0; x < width; x += tileSize) {
            const int id = static_cast<int>(_jobs.size());
            _jobs.push_back(JobMessage{id, _scene, width, height, x, y,
                                       std::min(tileSize, width - x),
                                       std::min(tileSize, height - y)});
            _pending.push_back(id);
        }
    }
    _done.assign(_jobs.size(), false);
    _remaining = static_cast<int>(_jobs.size());
}

int TileScheduler::holders(int job) const {
    return static_cast<int>(std::count_if(_assignments.begin(), _assignments.end(),
                                          [job](const auto& entry) { return entry.second.job == job; }));
}

void TileScheduler::requeue(int job) {
    if (!_done[job] && holders(job) == 0 &&
        std::find(_pending.begin(), _pending.end(), job) == _pending.end()) {
        _pending.push_front(job); // retried first: it is already late
    }
}

std::optional<JobMessage> TileScheduler::assign(WorkerId worker, Clock::time_point now) {
    if (done() || _assignments.contains(worker)) {
        return std::nullopt;
    }
    while (!_pending.empty()) {
        const int job = _pending.front();
        _pending.pop_front();
        if (!_done[job]) {
            _assignments[worker] = Assignment{job, now};
            return _jobs[job];
        }
    }
    // Nothing waiting: copy the tile in flight with the fewest holders, the
    // oldest first among equals.
    std::optional<int> best;
    Clock::time_point bestStart{};
    int bestHolders = 0;
    for (const auto& [other, assignment] : _assignments) {
        const int count = holders(assignment.job);
        if (!best || count < bestHolders ||
            (count == bestHolders && assignment.started < bestStart)) {
            best = assignment.job;
            bestStart = assignment.started;
            bestHolders = count;
        }
    }
    if (!best) {
        return std::nullopt;
    }
    _assignments[worker] = Assignment{*best, now};
    return _jobs[*best];
}

bool TileScheduler::accept(WorkerId worker, const ResultMessage& result) {
    const auto found = _assignments.find(worker);
    if (found == _assignments.end()) {
        return false;
    }
    const int job = found->second.job;
    _assignments.erase(found);
    const JobMessage& expected = _jobs[job];
    if (result.id != job || result.width != expected.width ||
        result.height != expected.height || !intact(result)) {
        requeue(job);
        return false;
    }
    if (_done[job]) {
        return true;
    }
    const Image tile = fromRgb8(result.pixels, result.width, result.height);
    for (int row = 0; row < tile.height(); ++row) {
        for (int column = 0; column < tile.width(); ++column) {
            _image.setPixel(expected.x + column, expected.y + row, tile.pixel(column, row));
        }
    }
    _done[job] = true;
    --_remaining;
    return true;
}

void TileScheduler::release(WorkerId worker) {
    const auto found = _assignments.find(worker);
    if (found == _assignments.end()) {
        return;
    }
    const int job = found->second.job;
    _assignments.erase(found);
    requeue(job);
}

std::vector<TileScheduler::WorkerId> TileScheduler::expire(Clock::time_point now) {
    std::vector<WorkerId> late;
    for (const auto& [worker, assignment] : _assignments) {
        if (now - assignment.started > _timeout) {
            late.push_back(worker);
        }
    }
    for (const WorkerId worker : late) {
        release(worker);
    }
    return late;
}
