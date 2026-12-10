#include "distributed/controller_session.h"

#include <exception>
#include <utility>
#include <vector>

#include "distributed/pixel_codec.h"
#include "distributed/protocol.h"

ControllerSession::ControllerSession(TileScheduler& scheduler, TileCanvas& canvas,
                                     PeerLink& link, std::ostream& log)
    : _scheduler(scheduler), _canvas(canvas), _link(link), _log(log) {}

void ControllerSession::connected(PeerId peer) { _peers[peer] = Peer{}; }

void ControllerSession::received(PeerId id, std::string_view bytes) {
    const auto found = _peers.find(id);
    if (found == _peers.end()) {
        return;
    }
    Peer& peer = found->second;
    std::string reason;
    try {
        peer.reader.feed(bytes);
        while (reason.empty()) {
            auto message = peer.reader.next();
            if (!message) {
                break;
            }
            reason = handle(peer, id, *message);
        }
    } catch (const std::exception& error) {
        reason = error.what();
    }
    if (!reason.empty()) {
        drop(id, reason);
    }
}

void ControllerSession::disconnected(PeerId peer) {
    _scheduler.release(peer);
    if (_peers.erase(peer) > 0) {
        _log << "worker " << peer << " hung up" << std::endl;
    }
}

void ControllerSession::tick(TileScheduler::Clock::time_point now) {
    for (const PeerId late : _scheduler.expire(now)) {
        drop(late, "too slow");
    }
    for (auto& [id, peer] : _peers) {
        if (!peer.ready) {
            continue;
        }
        if (const auto job = _scheduler.assign(id, now)) {
            _link.send(id, encode(*job));
        }
    }
}

std::string ControllerSession::handle(Peer& peer, PeerId id, Message& message) {
    if (auto* hello = std::get_if<HelloMessage>(&message)) {
        if (peer.ready) {
            return "said hello twice";
        }
        peer.ready = true;
        peer.name = std::move(hello->name);
        _log << "worker " << peer.name << " joined" << std::endl;
        return {};
    }
    if (!peer.ready) {
        return "did not say hello first";
    }
    if (const auto* result = std::get_if<ResultMessage>(&message)) {
        return handleResult(id, *result);
    }
    if (const auto* fail = std::get_if<FailMessage>(&message)) {
        return "failed tile " + std::to_string(fail->id) + ": " + fail->reason;
    }
    return "sent a message only a controller sends";
}

std::string ControllerSession::handleResult(PeerId id, const ResultMessage& result) {
    switch (_scheduler.accept(id, result)) {
    case TileScheduler::Verdict::Rejected:
        ++_rejected;
        return "sent a bad result for tile " + std::to_string(result.id);
    case TileScheduler::Verdict::AlreadyDone:
        return {};
    case TileScheduler::Verdict::Accepted:
        break;
    }
    const JobMessage& job = _scheduler.job(result.id);
    _canvas.paint(job.x, job.y, fromRgb8(result.pixels, result.width, result.height));
    const int done = tilesDone();
    if (done % 50 == 0 || complete()) {
        _log << done << '/' << tilesTotal() << " tiles" << std::endl;
    }
    return {};
}

void ControllerSession::drop(PeerId peer, const std::string& reason) {
    _scheduler.release(peer);
    const auto found = _peers.find(peer);
    if (found == _peers.end()) {
        return;
    }
    _log << "dropped worker " << (found->second.name.empty() ? "?" : found->second.name) << ": "
         << reason << std::endl;
    _peers.erase(found);
    _link.disconnect(peer);
}
