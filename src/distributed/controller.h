#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <ostream>
#include <string>

#include "distributed/message_reader.h"
#include "distributed/protocol.h"
#include "distributed/tile_scheduler.h"
#include "image/image.h"
#include "net/tcp.h"

struct ControllerOptions {
    std::string scene = "demo";
    int width = 1920;
    int height = 1080;
    int tileSize = 32;
    // A worker holding a tile longer than this is dropped and the tile retried.
    std::chrono::milliseconds jobTimeout{30'000};
    // Stop and keep what is done after this long; zero means no deadline.
    std::chrono::milliseconds deadline{0};
    // How often snapshot is called while rendering; zero means never.
    std::chrono::milliseconds snapshotInterval{0};
};

// Hands tiles to the workers that connect, checks what they send back and
// puts the image together. Single-threaded around poll(). A worker that
// breaks the protocol, sends a bad result, fails a job, disconnects or is
// too slow is dropped and its tile goes to another; it may connect again.
class Controller {
public:
    using Snapshot = std::function<void(const Image&)>;

    // Throws std::invalid_argument for bad options (see TileScheduler).
    Controller(TcpListener listener, ControllerOptions options, std::ostream& log,
               Snapshot snapshot = {});

    // Renders until every tile is done, the deadline passes or stop is set,
    // and returns the image: tiles not done are black.
    Image run(const std::atomic<bool>& stop);

    bool complete() const { return _scheduler.done(); }
    int tilesDone() const { return _scheduler.total() - _scheduler.remaining(); }
    int tilesTotal() const { return _scheduler.total(); }
    // Results refused because they were damaged, mislabelled or the wrong size.
    int rejected() const { return _rejected; }

private:
    struct Peer {
        TcpStream stream;
        MessageReader reader;
        std::string name;
        bool ready = false;
    };

    void acceptPeers();
    // False if the peer must be dropped.
    bool readFrom(int id, Peer& peer, std::string& reason);
    bool handle(int id, Peer& peer, Message& message, std::string& reason);
    void dispatch(TileScheduler::Clock::time_point now);
    void drop(int id, const std::string& reason);

    TcpListener _listener;
    ControllerOptions _options;
    std::ostream& _log;
    Snapshot _snapshot;
    TileScheduler _scheduler;
    std::map<int, Peer> _peers;
    int _nextId = 0;
    int _rejected = 0;
};
