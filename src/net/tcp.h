#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

// Thin RAII wrappers over POSIX TCP sockets. Errors throw std::system_error.

// A connected socket. Move-only; closes on destruction.
class TcpStream {
public:
    explicit TcpStream(int fd);
    ~TcpStream();
    TcpStream(TcpStream&& other) noexcept;
    TcpStream& operator=(TcpStream&& other) noexcept;
    TcpStream(const TcpStream&) = delete;
    TcpStream& operator=(const TcpStream&) = delete;

    // Resolves host (a name or address) and connects.
    static TcpStream connect(const std::string& host, std::uint16_t port);

    // Sends every byte, blocking until done. Never raises SIGPIPE.
    void sendAll(std::string_view bytes);
    // Blocks until some bytes arrive; 0 means the peer closed the connection.
    std::size_t receive(char* buffer, std::size_t size);
    // Probes an idle connection so a peer that vanished is noticed within
    // about idleSeconds + 3 * 5 seconds instead of never.
    void keepAlive(int idleSeconds);
    // Gives up on a send that blocks longer than this.
    void sendTimeout(int seconds);

    int fd() const { return _fd; }

private:
    int _fd;
};

// A listening socket on every interface. Move-only; closes on destruction.
class TcpListener {
public:
    // Port 0 picks a free port; see port().
    explicit TcpListener(std::uint16_t port);
    ~TcpListener();
    TcpListener(TcpListener&& other) noexcept;
    TcpListener& operator=(TcpListener&&) = delete;
    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;

    std::uint16_t port() const { return _port; }
    int fd() const { return _fd; }
    // A waiting connection, or nothing if none is waiting (never blocks).
    std::optional<TcpStream> accept();

private:
    int _fd;
    std::uint16_t _port;
};
