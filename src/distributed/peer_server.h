#pragma once

#include <chrono>

#include "distributed/peer_events.h"

// What the controller's loop needs from a transport: wait a little for
// network activity and report it, and hang up on everyone at the end.
class PeerServer {
public:
    virtual ~PeerServer() = default;
    // Accepts new peers and reads what arrived, reporting each to events;
    // waits at most wait when nothing happens.
    virtual void pump(PeerEvents& events, std::chrono::milliseconds wait) = 0;
    virtual void closeAll() = 0;
};
