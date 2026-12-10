#include "distributed/controller.h"

#include <utility>

namespace {
constexpr std::chrono::milliseconds pumpWait{50};
}

Controller::Controller(PeerServer& server, ControllerSession& session, const TileCanvas& canvas,
                       RenderLimits limits, Now now, Snapshot snapshot, std::ostream& log)
    : _server(server), _session(session), _canvas(canvas), _limits(limits), _now(std::move(now)),
      _snapshot(std::move(snapshot)), _log(log) {}

bool Controller::run(const std::atomic<bool>& stop) {
    const Clock::time_point start = _now();
    Clock::time_point lastSnapshot = start;
    _log << "rendering " << _session.tilesTotal() << " tiles" << std::endl;

    while (!_session.complete() && !stop) {
        const Clock::time_point now = _now();
        if (_limits.deadline.count() > 0 && now - start >= _limits.deadline) {
            _log << "deadline reached" << std::endl;
            break;
        }
        if (_snapshot && _limits.snapshotInterval.count() > 0 &&
            now - lastSnapshot >= _limits.snapshotInterval) {
            _snapshot(_canvas.image());
            lastSnapshot = now;
        }
        _session.tick(now);
        _server.pump(_session, pumpWait);
    }

    const double seconds = std::chrono::duration<double>(_now() - start).count();
    _log << (_session.complete() ? "done: " : "stopped: ") << _session.tilesDone() << '/'
         << _session.tilesTotal() << " tiles in " << seconds << " s, " << _session.rejected()
         << " results rejected" << std::endl;
    _server.closeAll(); // workers see the connection close and wait for the next controller
    return _session.complete();
}
