#include "distributed/message_reader.h"

#include <utility>

#include "distributed/protocol.h"

void MessageReader::feed(const char* data, std::size_t size) {
    // Drop what has been consumed before growing the buffer.
    if (_start > 0) {
        _buffer.erase(0, _start);
        _start = 0;
    }
    _buffer.append(data, size);
}

std::optional<Message> MessageReader::next() {
    if (_pendingResult) {
        return takePixels();
    }
    const std::size_t end = _buffer.find('\n', _start);
    const std::size_t length = (end == std::string::npos ? _buffer.size() : end) - _start;
    if (length > maxLineLength) {
        throw ProtocolError("Line too long");
    }
    if (end == std::string::npos) {
        return std::nullopt;
    }
    std::string_view line(_buffer.data() + _start, length);
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    Message message = decodeLine(line);
    _start = end + 1;
    if (auto* result = std::get_if<ResultMessage>(&message)) {
        _pendingResult = std::move(*result);
        return takePixels();
    }
    return message;
}

std::optional<Message> MessageReader::takePixels() {
    const std::size_t needed =
        static_cast<std::size_t>(_pendingResult->width) * _pendingResult->height * 3;
    if (_buffer.size() - _start < needed) {
        return std::nullopt;
    }
    const auto first = _buffer.begin() + static_cast<std::ptrdiff_t>(_start);
    _pendingResult->pixels.assign(first, first + static_cast<std::ptrdiff_t>(needed));
    _start += needed;
    Message message = std::move(*_pendingResult);
    _pendingResult.reset();
    return message;
}
