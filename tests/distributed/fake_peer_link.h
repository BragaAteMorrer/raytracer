#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "distributed/message_reader.h"
#include "distributed/peer_link.h"

// Records what the session sends and whom it hangs up on, instead of using
// a network.
class FakePeerLink final : public PeerLink {
public:
    void send(PeerId peer, const std::string& bytes) override { _sent[peer] += bytes; }
    void disconnect(PeerId peer) override { _disconnected.insert(peer); }

    bool disconnected(PeerId peer) const { return _disconnected.contains(peer); }

    // The messages sent to peer since the last call.
    std::vector<Message> takeMessages(PeerId peer) {
        MessageReader reader;
        reader.feed(_sent[peer]);
        _sent[peer].clear();
        std::vector<Message> messages;
        while (auto message = reader.next()) {
            messages.push_back(std::move(*message));
        }
        return messages;
    }

private:
    std::map<PeerId, std::string> _sent;
    std::set<PeerId> _disconnected;
};
