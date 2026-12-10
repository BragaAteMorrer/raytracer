#pragma once
#include <chrono>
#include <optional>
#include <string>
#include <stdexcept>
#include <vector>
#include <cstddef>
#include "distributed/scene.h"

namespace network {
using distributed::Json;
using distributed::Bytes;
using Milliseconds=std::chrono::milliseconds;
inline constexpr std::size_t maxFrame=64u*1024u*1024u;
class Socket {
public:
    explicit Socket(int fd=-1):_fd(fd){}
    ~Socket();
    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;
    Socket(const Socket&)=delete;
    Socket& operator=(const Socket&)=delete;
    int fd() const { return _fd; }
    void close() noexcept;
private:
    int _fd;
};
Socket connectTo(const std::string& address);
Socket listenOn(int port);
std::optional<Socket> acceptOne(const Socket& listener,Milliseconds timeout);
Bytes encodeFrame(const Json& message);
// Distinguish invalid wire data from transport failure for accurate reporting.
class ProtocolError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};
class FrameReader {
public:
    void append(const unsigned char* data,std::size_t size);
    std::optional<Json> pop();
private:
    Bytes _bytes;
    std::size_t _offset=0;
};
class Connection {
public:
    explicit Connection(Socket socket):_socket(std::move(socket)){}
    void send(const Json& message,Milliseconds timeout=Milliseconds(10000));
    std::optional<Json> receive(Milliseconds timeout);
    void close() noexcept { _socket.close(); }
private:
    Socket _socket;
    FrameReader _reader;
};
std::string base64(const Bytes& data);
Bytes unbase64(const std::string& text);
}
