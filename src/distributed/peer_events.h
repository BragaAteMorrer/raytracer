#pragma once

#include <string_view>

#include "distributed/peer_link.h"

// What a transport tells whoever handles its peers.
class PeerEvents {
public:
    virtual ~PeerEvents() = default;
    virtual void connected(PeerId peer) = 0;
    // Bytes as they arrived: messages may be split or joined arbitrarily.
    virtual void received(PeerId peer, std::string_view bytes) = 0;
    // The peer hung up or the connection broke (not after PeerLink::disconnect).
    virtual void disconnected(PeerId peer) = 0;
};
