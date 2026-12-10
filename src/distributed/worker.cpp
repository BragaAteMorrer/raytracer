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

void Worker::serve(TcpStream& stream) const {
    stream.sendAll(encode(HelloMessage{_name}));
    MessageReader reader;
    std::array<char, 64 * 1024> buffer{};
    for (;;) {
        const std::size_t received = stream.receive(buffer.data(), buffer.size());
        if (received == 0) {
            return;
        }
        reader.feed(buffer.data(), received);
        while (auto message = reader.next()) {
            const auto* job = std::get_if<JobMessage>(&*message);
            if (job == nullptr) {
                throw ProtocolError("A worker only expects JOB messages");
            }
            std::string reply;
            try {
                reply = encode(makeResult(job->id, _renderer.render(*job)));
            } catch (const std::exception& error) {
                _log << "job " << job->id << " failed: " << error.what() << std::endl;
                reply = encode(FailMessage{job->id, error.what()});
            }
            stream.sendAll(reply);
        }
    }
}

void Worker::run(const std::string& host, std::uint16_t port, const std::atomic<bool>& stop,
                 std::chrono::milliseconds retryDelay) const {
    while (!stop) {
        try {
            TcpStream stream = TcpStream::connect(host, port);
            stream.keepAlive(10);
            _log << _name << " connected to " << host << ':' << port << std::endl;
            serve(stream);
            _log << "controller closed the connection" << std::endl;
        } catch (const std::exception& error) {
            _log << "connection lost: " << error.what() << std::endl;
        }
        if (!stop) {
            std::this_thread::sleep_for(retryDelay);
        }
    }
}
