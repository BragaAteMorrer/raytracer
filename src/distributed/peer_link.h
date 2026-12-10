#pragma once

#include <string>

// A connected peer, as the transport numbers it.
using PeerId = int;

// What the controller's logic needs from the network, and nothing more:
// write to a peer, or hang up on it. Implemented by the TCP transport, and by
// a fake in tests.
class PeerLink {
public:
    virtual ~PeerLink() = default;
    // Queues or writes bytes for peer. A peer that cannot be written to is
    // reported later as disconnected, not by throwing.
    virtual void send(PeerId peer, const std::string& bytes) = 0;
    // Closes the connection. The transport does not report it back.
    virtual void disconnect(PeerId peer) = 0;
};
