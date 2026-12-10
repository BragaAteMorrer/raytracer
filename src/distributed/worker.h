#pragma once

#include <atomic>
#include <chrono>
#include <ostream>
#include <string>

#include "distributed/connection.h"
#include "distributed/job_renderer.h"

// Renders jobs for whichever controller is at the other end of the
// connection. It knows no sockets: it is given a Connection or a Connector.
//
// Holds references: renderer and log must outlive it.
class Worker {
public:
    // Throws std::invalid_argument if name is empty or has spaces.
    Worker(std::string name, const JobRenderer& renderer, std::ostream& log);

    const std::string& name() const { return _name; }

    // Says hello, then renders each job it is sent and replies with RESULT,
    // or FAIL if the job cannot be rendered, until the controller closes the
    // connection. Throws ProtocolError for a message a worker does not expect;
    // errors from the connection are passed on.
    void serve(Connection& connection) const;

    // Connects and serves; whenever the connection cannot be made, ends or
    // breaks, waits retryDelay and connects again. Only returns once stop is
    // set (checked between connections).
    void run(Connector& connector, const std::atomic<bool>& stop,
             std::chrono::milliseconds retryDelay) const;

private:
    std::string reply(const JobMessage& job) const;

    std::string _name;
    const JobRenderer& _renderer;
    std::ostream& _log;
};
