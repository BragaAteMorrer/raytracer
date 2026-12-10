#include "distributed/controller.h"

#include <array>
#include <cerrno>
#include <system_error>
#include <exception>
#include <utility>
#include <vector>

#include <poll.h>

namespace {
using Clock = TileScheduler::Clock;
constexpr int pollMilliseconds = 50;
}

Controller::Controller(TcpListener listener, ControllerOptions options, std::ostream& log,
                       Snapshot snapshot)
    : _listener(std::move(listener)), _options(std::move(options)), _log(log),
      _snapshot(std::move(snapshot)),
      _scheduler(_options.scene, _options.width, _options.height, _options.tileSize,
                 _options.jobTimeout) {}

Image Controller::run(const std::atomic<bool>& stop) {
    const Clock::time_point start = Clock::now();
    Clock::time_point lastSnapshot = start;
    _log << "rendering " << _options.scene << ' ' << _options.width << 'x' << _options.height
         << " in " << _scheduler.total() << " tiles on port " << _listener.port() << std::endl;

    while (!_scheduler.done() && !stop) {
        const Clock::time_point now = Clock::now();
        if (_options.deadline.count() > 0 && now - start >= _options.deadline) {
            _log << "deadline reached: keeping " << tilesDone() << '/' << tilesTotal() << " tiles"
                 << std::endl;
            break;
        }
        if (_snapshot && _options.snapshotInterval.count() > 0 &&
            now - lastSnapshot >= _options.snapshotInterval) {
            _snapshot(_scheduler.image());
            lastSnapshot = now;
        }

        std::vector<pollfd> fds{{_listener.fd(), POLLIN, 0}};
        std::vector<int> ids;
        for (const auto& [id, peer] : _peers) {
            fds.push_back({peer.stream.fd(), POLLIN, 0});
            ids.push_back(id);
        }
        if (::poll(fds.data(), fds.size(), pollMilliseconds) < 0 && errno != EINTR) {
            throw std::system_error(errno, std::generic_category(), "poll");
        }
        if (fds[0].revents & POLLIN) {
            acceptPeers();
        }
        for (std::size_t i = 1; i < fds.size(); ++i) {
            if (fds[i].revents == 0) {
                continue;
            }
            const int id = ids[i - 1];
            std::string reason;
            if (!readFrom(id, _peers.at(id), reason)) {
                drop(id, reason);
            }
        }
        for (const int id : _scheduler.expire(Clock::now())) {
            drop(id, "too slow");
        }
        dispatch(Clock::now());
    }

    const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    _log << (_scheduler.done() ? "done: " : "stopped: ") << tilesDone() << '/' << tilesTotal()
         << " tiles in " << seconds << " s, " << _rejected << " results rejected" << std::endl;
    _peers.clear(); // workers see the connection close and wait for the next controller
    return _scheduler.image();
}

void Controller::acceptPeers() {
    while (auto stream = _listener.accept()) {
        try {
            stream->sendTimeout(10);
            stream->keepAlive(10);
        } catch (const std::exception&) {
            continue;
        }
        _peers.emplace(_nextId++, Peer{std::move(*stream), MessageReader{}, {}, false});
    }
}

bool Controller::readFrom(int id, Peer& peer, std::string& reason) {
    std::array<char, 64 * 1024> buffer{};
    try {
        const std::size_t received = peer.stream.receive(buffer.data(), buffer.size());
        if (received == 0) {
            reason = "disconnected";
            return false;
        }
        peer.reader.feed(buffer.data(), received);
        while (auto message = peer.reader.next()) {
            if (!handle(id, peer, *message, reason)) {
                return false;
            }
        }
        return true;
    } catch (const std::exception& error) {
        reason = error.what();
        return false;
    }
}

bool Controller::handle(int id, Peer& peer, Message& message, std::string& reason) {
    if (auto* hello = std::get_if<HelloMessage>(&message)) {
        if (peer.ready) {
            reason = "said hello twice";
            return false;
        }
        peer.ready = true;
        peer.name = std::move(hello->name);
        _log << "worker " << peer.name << " joined (" << _peers.size() << " connected)"
             << std::endl;
        return true;
    }
    if (!peer.ready) {
        reason = "did not say hello first";
        return false;
    }
    if (auto* result = std::get_if<ResultMessage>(&message)) {
        if (!_scheduler.accept(id, *result)) {
            ++_rejected;
            reason = "sent a bad result for tile " + std::to_string(result->id);
            return false;
        }
        const int done = tilesDone();
        if (done % 50 == 0 || _scheduler.done()) {
            _log << done << '/' << tilesTotal() << " tiles" << std::endl;
        }
        return true;
    }
    if (const auto* fail = std::get_if<FailMessage>(&message)) {
        reason = "failed tile " + std::to_string(fail->id) + ": " + fail->reason;
        return false;
    }
    reason = "sent a message only a controller sends";
    return false;
}

void Controller::dispatch(Clock::time_point now) {
    std::vector<std::pair<int, std::string>> broken;
    for (auto& [id, peer] : _peers) {
        if (!peer.ready) {
            continue;
        }
        if (const auto job = _scheduler.assign(id, now)) {
            try {
                peer.stream.sendAll(encode(*job));
            } catch (const std::exception& error) {
                broken.emplace_back(id, error.what());
            }
        }
    }
    for (const auto& [id, reason] : broken) {
        drop(id, reason);
    }
}

void Controller::drop(int id, const std::string& reason) {
    _scheduler.release(id);
    const auto found = _peers.find(id);
    if (found == _peers.end()) {
        return;
    }
    _log << "dropped worker " << (found->second.name.empty() ? "?" : found->second.name) << ": "
         << reason << std::endl;
    _peers.erase(found);
}
