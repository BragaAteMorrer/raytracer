#include "net/tcp.h"

#include <cerrno>
#include <cstring>
#include <memory>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

namespace {
[[noreturn]] void fail(const char* what) {
    throw std::system_error(errno, std::generic_category(), what);
}

void setOption(int fd, int level, int name, int value) {
    if (::setsockopt(fd, level, name, &value, sizeof value) != 0) {
        fail("setsockopt");
    }
}
}

TcpStream::TcpStream(int fd) : _fd(fd) {}

TcpStream::~TcpStream() {
    if (_fd >= 0) {
        ::close(_fd);
    }
}

TcpStream::TcpStream(TcpStream&& other) noexcept : _fd(std::exchange(other._fd, -1)) {}

TcpStream& TcpStream::operator=(TcpStream&& other) noexcept {
    if (this != &other) {
        if (_fd >= 0) {
            ::close(_fd);
        }
        _fd = std::exchange(other._fd, -1);
    }
    return *this;
}

TcpStream TcpStream::connect(const std::string& host, std::uint16_t port) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    const std::string service = std::to_string(port);
    if (const int error = ::getaddrinfo(host.c_str(), service.c_str(), &hints, &found);
        error != 0) {
        throw std::system_error(std::make_error_code(std::errc::host_unreachable),
                                "Cannot resolve " + host + ": " + ::gai_strerror(error));
    }
    int lastError = ECONNREFUSED;
    for (addrinfo* address = found; address != nullptr; address = address->ai_next) {
        const int fd = ::socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (fd < 0) {
            lastError = errno;
            continue;
        }
        if (::connect(fd, address->ai_addr, address->ai_addrlen) == 0) {
            ::freeaddrinfo(found);
            TcpStream stream(fd);
            setOption(fd, IPPROTO_TCP, TCP_NODELAY, 1);
            return stream;
        }
        lastError = errno;
        ::close(fd);
    }
    ::freeaddrinfo(found);
    throw std::system_error(lastError, std::generic_category(),
                            "Cannot connect to " + host + ":" + service);
}

void TcpStream::send(std::string_view bytes) {
    while (!bytes.empty()) {
        const ssize_t sent = ::send(_fd, bytes.data(), bytes.size(), MSG_NOSIGNAL);
        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            fail("send");
        }
        bytes.remove_prefix(static_cast<std::size_t>(sent));
    }
}

std::size_t TcpStream::receive(char* buffer, std::size_t size) {
    for (;;) {
        const ssize_t received = ::recv(_fd, buffer, size, 0);
        if (received >= 0) {
            return static_cast<std::size_t>(received);
        }
        if (errno != EINTR) {
            fail("recv");
        }
    }
}

void TcpStream::keepAlive(int idleSeconds) {
    setOption(_fd, SOL_SOCKET, SO_KEEPALIVE, 1);
#ifdef TCP_KEEPIDLE
    setOption(_fd, IPPROTO_TCP, TCP_KEEPIDLE, idleSeconds);
    setOption(_fd, IPPROTO_TCP, TCP_KEEPINTVL, 5);
    setOption(_fd, IPPROTO_TCP, TCP_KEEPCNT, 3);
#else
    (void)idleSeconds;
#endif
}

void TcpStream::sendTimeout(int seconds) {
    timeval timeout{};
    timeout.tv_sec = seconds;
    if (::setsockopt(_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout) != 0) {
        fail("setsockopt");
    }
}

TcpListener::TcpListener(std::uint16_t port) : _fd(::socket(AF_INET, SOCK_STREAM, 0)), _port(0) {
    if (_fd < 0) {
        fail("socket");
    }
    try {
        setOption(_fd, SOL_SOCKET, SO_REUSEADDR, 1);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_ANY);
        address.sin_port = htons(port);
        if (::bind(_fd, reinterpret_cast<sockaddr*>(&address), sizeof address) != 0) {
            fail("bind");
        }
        if (::listen(_fd, 128) != 0) {
            fail("listen");
        }
        socklen_t length = sizeof address;
        if (::getsockname(_fd, reinterpret_cast<sockaddr*>(&address), &length) != 0) {
            fail("getsockname");
        }
        _port = ntohs(address.sin_port);
        if (::fcntl(_fd, F_SETFL, ::fcntl(_fd, F_GETFL) | O_NONBLOCK) != 0) {
            fail("fcntl");
        }
    } catch (...) {
        ::close(_fd);
        throw;
    }
}

TcpListener::~TcpListener() {
    if (_fd >= 0) {
        ::close(_fd);
    }
}

TcpListener::TcpListener(TcpListener&& other) noexcept
    : _fd(std::exchange(other._fd, -1)), _port(other._port) {}

std::optional<TcpStream> TcpListener::accept() {
    for (;;) {
        const int fd = ::accept(_fd, nullptr, nullptr);
        if (fd >= 0) {
            TcpStream stream(fd);
            // accept() does not pass O_NONBLOCK on in Linux, but be explicit.
            ::fcntl(fd, F_SETFL, ::fcntl(fd, F_GETFL) & ~O_NONBLOCK);
            setOption(fd, IPPROTO_TCP, TCP_NODELAY, 1);
            return stream;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == ECONNABORTED) {
            return std::nullopt;
        }
        fail("accept");
    }
}

TcpConnector::TcpConnector(std::string host, std::uint16_t port)
    : _host(std::move(host)), _port(port) {}

std::unique_ptr<Connection> TcpConnector::connect() {
    auto stream = std::make_unique<TcpStream>(TcpStream::connect(_host, _port));
    stream->keepAlive(10);
    return stream;
}
