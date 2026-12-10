#pragma once

#include <map>

#include "distributed/peer_link.h"
#include "distributed/peer_server.h"
#include "net/tcp.h"

// The controller's transport over TCP: accepts workers on a listener and
// waits on all of them with poll(). It knows nothing of the protocol.
class TcpPeerServer final : public PeerServer, public PeerLink {
public:
    explicit TcpPeerServer(TcpListener listener);

    std::uint16_t port() const { return _listener.port(); }

    void pump(PeerEvents& events, std::chrono::milliseconds wait) override;
    void closeAll() override;

    // A send that fails closes the peer; pump() then reports it disconnected.
    void send(PeerId peer, const std::string& bytes) override;
    void disconnect(PeerId peer) override;

private:
    void acceptAll(PeerEvents& events);

    TcpListener _listener;
    std::map<PeerId, TcpStream> _peers;
    std::map<PeerId, bool> _broken; // send failed: report at the next pump
    PeerId _nextId = 0;
};
