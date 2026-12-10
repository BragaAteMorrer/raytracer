#pragma once

#include <atomic>
#include <chrono>
#include <functional>
#include <ostream>

#include "distributed/controller_session.h"
#include "distributed/peer_server.h"
#include "distributed/tile_canvas.h"
#include "image/image.h"

// When a render stops early and how often its progress is shown.
struct RenderLimits {
    // Stop and keep what is done after this long; zero means no deadline.
    std::chrono::milliseconds deadline{0};
    // How often the snapshot is called while rendering; zero means never.
    std::chrono::milliseconds snapshotInterval{0};
};

// The controller's loop: pumps the transport into the session until the
// image is complete, the deadline passes or stop is set. It knows no sockets
// and reads time only through now, so it is tested with fakes.
//
// Holds references: server, session, canvas and log must outlive it.
class Controller {
public:
    using Clock = TileScheduler::Clock;
    using Now = std::function<Clock::time_point()>;
    using Snapshot = std::function<void(const Image&)>;

    Controller(PeerServer& server, ControllerSession& session, const TileCanvas& canvas,
               RenderLimits limits, Now now, Snapshot snapshot, std::ostream& log);

    // True if every tile was rendered. Hangs up on every worker before returning.
    bool run(const std::atomic<bool>& stop);

private:
    PeerServer& _server;
    ControllerSession& _session;
    const TileCanvas& _canvas;
    RenderLimits _limits;
    Now _now;
    Snapshot _snapshot;
    std::ostream& _log;
};
