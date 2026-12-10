#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include "distributed/messages.h"

// Turns bytes, as they arrive in any number of pieces, back into messages:
// it finds where each one ends and leaves decoding a line to protocol.h.
class MessageReader {
public:
    // Lines longer than this are refused.
    static constexpr std::size_t maxLineLength = 1024;

    void feed(const char* data, std::size_t size);
    void feed(std::string_view data) { feed(data.data(), data.size()); }

    // The next complete message, or nothing until more bytes are fed.
    // Throws ProtocolError for malformed input; the reader is then unusable.
    std::optional<Message> next();

private:
    std::optional<Message> takePixels();

    std::string _buffer;
    std::size_t _start = 0;
    std::optional<ResultMessage> _pendingResult; // header read, waiting for pixels
};
