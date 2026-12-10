#include "distributed/worker.h"

#include <array>
#include <exception>
#include <stdexcept>
#include <thread>
#include <utility>

#include "distributed/message_reader.h"
#include "distributed/protocol.h"
#include "distributed/tile_result.h"

Worker::Worker(std::string name, const JobRenderer& renderer, std::ostream& log)
    : _name(std::move(name)), _renderer(renderer), _log(log) {
    if (_name.empty() || _name.find_first_of(" \r\n") != std::string::npos) {
        throw std::invalid_argument("A worker's name must be one word");
    }
}

void Worker::serve(Connection& connection) const {
    connection.send(encode(HelloMessage{_name}));
    MessageReader reader;
    std::array<char, 64 * 1024> buffer{};
    for (;;) {
        const std::size_t received = connection.receive(buffer.data(), buffer.size());
        if (received == 0) {
            return;
        }
        reader.feed(buffer.data(), received);
        while (auto message = reader.next()) {
            const auto* job = std::get_if<JobMessage>(&*message);
            if (job == nullptr) {
                throw ProtocolError("A worker only expects JOB messages");
            }
            connection.send(reply(*job));
        }
    }
}

std::string Worker::reply(const JobMessage& job) const {
    try {
        return encode(makeResult(job.id, _renderer.render(job)));
    } catch (const std::exception& error) {
        _log << "job " << job.id << " failed: " << error.what() << std::endl;
        return encode(FailMessage{job.id, error.what()});
    }
}

void Worker::run(Connector& connector, const std::atomic<bool>& stop,
                 std::chrono::milliseconds retryDelay) const {
    while (!stop) {
        try {
            const std::unique_ptr<Connection> connection = connector.connect();
            _log << _name << " connected" << std::endl;
            serve(*connection);
            _log << "controller closed the connection" << std::endl;
        } catch (const std::exception& error) {
            _log << "connection lost: " << error.what() << std::endl;
        }
        if (!stop) {
            std::this_thread::sleep_for(retryDelay);
        }
    }
}
