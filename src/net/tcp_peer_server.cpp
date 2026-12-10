#include "net/tcp_peer_server.h"

#include <array>
#include <cerrno>
#include <exception>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <poll.h>

TcpPeerServer::TcpPeerServer(TcpListener listener) : _listener(std::move(listener)) {}

void TcpPeerServer::pump(PeerEvents& events, std::chrono::milliseconds wait) {
    for (const auto& [id, broken] : std::exchange(_broken, {})) {
        if (broken && _peers.erase(id) > 0) {
            events.disconnected(id);
        }
    }

    std::vector<pollfd> fds{{_listener.fd(), POLLIN, 0}};
    std::vector<PeerId> ids;
    for (const auto& [id, stream] : _peers) {
        fds.push_back({stream.fd(), POLLIN, 0});
        ids.push_back(id);
    }
    if (::poll(fds.data(), fds.size(), static_cast<int>(wait.count())) < 0) {
        if (errno == EINTR) {
            return;
        }
        throw std::system_error(errno, std::generic_category(), "poll");
    }
    if (fds[0].revents & POLLIN) {
        acceptAll(events);
    }
    std::array<char, 64 * 1024> buffer{};
    for (std::size_t i = 1; i < fds.size(); ++i) {
        if (fds[i].revents == 0) {
            continue;
        }
        const PeerId id = ids[i - 1];
        const auto found = _peers.find(id); // the session may have dropped it meanwhile
        if (found == _peers.end()) {
            continue;
        }
        std::size_t received = 0;
        try {
            received = found->second.receive(buffer.data(), buffer.size());
        } catch (const std::exception&) {
        }
        if (received == 0) {
            _peers.erase(found);
            events.disconnected(id);
        } else {
            events.received(id, std::string_view(buffer.data(), received));
        }
    }
}

void TcpPeerServer::acceptAll(PeerEvents& events) {
    while (auto stream = _listener.accept()) {
        try {
            stream->sendTimeout(10);
            stream->keepAlive(10);
        } catch (const std::exception&) {
            continue;
        }
        const PeerId id = _nextId++;
        _peers.emplace(id, std::move(*stream));
        events.connected(id);
    }
}

void TcpPeerServer::send(PeerId peer, const std::string& bytes) {
    const auto found = _peers.find(peer);
    if (found == _peers.end()) {
        return;
    }
    try {
        found->second.send(bytes);
    } catch (const std::exception&) {
        _broken[peer] = true;
    }
}

void TcpPeerServer::disconnect(PeerId peer) {
    _peers.erase(peer);
    _broken.erase(peer);
}

void TcpPeerServer::closeAll() {
    _peers.clear();
    _broken.clear();
}
