#pragma once

#include <cstddef>
#include <memory>
#include <string_view>

// A byte stream to one peer, as the worker sees it. Errors throw.
class Connection {
public:
    virtual ~Connection() = default;
    // Writes every byte.
    virtual void send(std::string_view bytes) = 0;
    // Waits for some bytes; 0 means the peer closed the connection.
    virtual std::size_t receive(char* buffer, std::size_t size) = 0;
};

// Opens connections to one place; throws if it cannot.
class Connector {
public:
    virtual ~Connector() = default;
    virtual std::unique_ptr<Connection> connect() = 0;
};
