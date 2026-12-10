#include <catch2/catch_test_macros.hpp>

#include <atomic>
#include <deque>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "distributed/message_reader.h"
#include "distributed/protocol.h"
#include "distributed/tile_result.h"
#include "distributed/worker.h"

namespace {
using namespace std::chrono_literals;

// Delivers scripted chunks, then reports the connection closed; keeps what is sent.
class FakeConnection final : public Connection {
public:
    explicit FakeConnection(std::deque<std::string> incoming) : _incoming(std::move(incoming)) {}

    void send(std::string_view bytes) override { sent += bytes; }
    std::size_t receive(char* buffer, std::size_t size) override {
        if (_incoming.empty()) {
            return 0;
        }
        std::string& chunk = _incoming.front();
        const std::size_t count = std::min(size, chunk.size());
        chunk.copy(buffer, count);
        chunk.erase(0, count);
        if (chunk.empty()) {
            _incoming.pop_front();
        }
        return count;
    }

    std::vector<Message> sentMessages() const {
        MessageReader reader;
        reader.feed(sent);
        std::vector<Message> messages;
        while (auto message = reader.next()) {
            messages.push_back(std::move(*message));
        }
        return messages;
    }

    std::string sent;

private:
    std::deque<std::string> _incoming;
};

// Every pixel 0.5 grey; only knows the scene "demo".
class GreyRenderer final : public JobRenderer {
public:
    Image render(const JobMessage& job) const override {
        if (job.scene != "demo") {
            throw std::invalid_argument("Unknown scene '" + job.scene + "'");
        }
        Image tile(job.width, job.height);
        for (int row = 0; row < job.height; ++row) {
            for (int column = 0; column < job.width; ++column) {
                tile.setPixel(column, row, Colour(0.5, 0.5, 0.5));
            }
        }
        return tile;
    }
};

// Runs one scripted step per connection attempt.
class ScriptedConnector final : public Connector {
public:
    std::vector<std::function<std::unique_ptr<Connection>()>> attempts;
    int calls = 0;

    std::unique_ptr<Connection> connect() override {
        return attempts.at(static_cast<std::size_t>(calls++))();
    }
};

const GreyRenderer renderer;
}

TEST_CASE("A worker says hello, renders each job and replies with its pixels") {
    std::ostringstream log;
    const Worker worker("w1", renderer, log);
    FakeConnection connection({encode(JobMessage{3, "demo", 8, 8, 2, 2, 3, 2}),
                               encode(JobMessage{4, "demo", 8, 8, 0, 0, 1, 1})});
    worker.serve(connection);

    const std::vector<Message> sent = connection.sentMessages();
    REQUIRE(sent.size() == 3);
    REQUIRE(std::get<HelloMessage>(sent[0]).name == "w1");
    const auto& first = std::get<ResultMessage>(sent[1]);
    REQUIRE(first.id == 3);
    REQUIRE(first.width == 3);
    REQUIRE(first.height == 2);
    REQUIRE(intact(first));
    REQUIRE(std::get<ResultMessage>(sent[2]).id == 4);
}

TEST_CASE("A job a worker cannot render is answered with FAIL, and work goes on") {
    std::ostringstream log;
    const Worker worker("w1", renderer, log);
    FakeConnection connection({encode(JobMessage{5, "other", 8, 8, 0, 0, 1, 1}) +
                               encode(JobMessage{6, "demo", 8, 8, 0, 0, 1, 1})});
    worker.serve(connection);

    const std::vector<Message> sent = connection.sentMessages();
    REQUIRE(std::get<FailMessage>(sent[1]).id == 5);
    REQUIRE(std::get<ResultMessage>(sent[2]).id == 6);
}

TEST_CASE("A worker refuses a message only a worker sends") {
    std::ostringstream log;
    const Worker worker("w1", renderer, log);
    FakeConnection connection({encode(HelloMessage{"impostor"})});
    REQUIRE_THROWS_AS(worker.serve(connection), ProtocolError);
}

TEST_CASE("A worker's name must be one word") {
    std::ostringstream log;
    REQUIRE_THROWS_AS(Worker("two words", renderer, log), std::invalid_argument);
    REQUIRE_THROWS_AS(Worker("", renderer, log), std::invalid_argument);
}

TEST_CASE("A worker keeps reconnecting, whatever goes wrong, until stopped") {
    std::ostringstream log;
    const Worker worker("w1", renderer, log);
    std::atomic<bool> stop{false};
    ScriptedConnector connector;
    connector.attempts = {
        []() -> std::unique_ptr<Connection> { throw std::runtime_error("refused"); },
        [] { return std::make_unique<FakeConnection>(std::deque<std::string>{}); },
        [] { return std::make_unique<FakeConnection>(std::deque<std::string>{"garbage\n"}); },
        [&]() -> std::unique_ptr<Connection> {
            stop = true;
            throw std::runtime_error("refused");
        },
    };
    worker.run(connector, stop, 1ms);
    REQUIRE(connector.calls == 4);
}
