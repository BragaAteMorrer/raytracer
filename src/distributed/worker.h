#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <ostream>
#include <string>

#include "distributed/job_renderer.h"
#include "net/tcp.h"

// Renders jobs for whichever controller is at the other end of the connection.
class Worker {
public:
    // Throws std::invalid_argument if name is empty or has spaces.
    Worker(std::string name, const JobRenderer& renderer, std::ostream& log);

    const std::string& name() const { return _name; }

    // Says hello, then renders each job it is sent and replies with RESULT,
    // or FAIL if the job cannot be rendered, until the controller closes the
    // connection. Throws ProtocolError for a malformed message and
    // std::system_error if the connection breaks.
    void serve(TcpStream& stream) const;

    // Connects to host:port and serves; whenever the connection cannot be
    // made, ends or breaks, waits retryDelay and connects again. Only returns
    // once stop is set (checked between connections).
    void run(const std::string& host, std::uint16_t port, const std::atomic<bool>& stop,
             std::chrono::milliseconds retryDelay) const;

private:
    std::string _name;
    const JobRenderer& _renderer;
    std::ostream& _log;
};
