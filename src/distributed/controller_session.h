#pragma once

#include <map>
#include <ostream>
#include <string>

#include "distributed/message_reader.h"
#include "distributed/peer_events.h"
#include "distributed/peer_link.h"
#include "distributed/tile_canvas.h"
#include "distributed/tile_scheduler.h"

// The controller's side of the protocol, with no I/O of its own: it reacts to
// what workers send, hands out tiles through a PeerLink and paints accepted
// tiles on the canvas. A worker that breaks the protocol, sends a bad result,
// fails a tile or is too slow is dropped and its tile goes to another; it may
// connect again.
//
// Holds references: scheduler, canvas, link and log must outlive it.
class ControllerSession final : public PeerEvents {
public:
    ControllerSession(TileScheduler& scheduler, TileCanvas& canvas, PeerLink& link,
                      std::ostream& log);

    void connected(PeerId peer) override;
    void received(PeerId peer, std::string_view bytes) override;
    void disconnected(PeerId peer) override;

    // Drops workers that held a tile too long, then gives every idle worker
    // a tile. Call it often.
    void tick(TileScheduler::Clock::time_point now);

    bool complete() const { return _scheduler.done(); }
    int tilesDone() const { return _scheduler.total() - _scheduler.remaining(); }
    int tilesTotal() const { return _scheduler.total(); }
    // Results refused because they were damaged, mislabelled or the wrong size.
    int rejected() const { return _rejected; }

private:
    struct Peer {
        MessageReader reader;
        std::string name;
        bool ready = false;
    };

    // Each returns the reason to drop the peer, or an empty string.
    std::string handle(Peer& peer, PeerId id, Message& message);
    std::string handleResult(PeerId id, const ResultMessage& result);
    void drop(PeerId peer, const std::string& reason);

    TileScheduler& _scheduler;
    TileCanvas& _canvas;
    PeerLink& _link;
    std::ostream& _log;
    std::map<PeerId, Peer> _peers;
    int _rejected = 0;
};
