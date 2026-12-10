#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "image/image.h"

// The farm's wire protocol (see docs/adr/0012-render-farm.md). Every message
// is one ASCII line ending in '\n', fields separated by single spaces; a
// RESULT line is followed by its pixels. This file is the only place that
// knows the format, so it is the only one to change if the client's differs.

// Malformed input: the peer is broken and the connection should be dropped.
class ProtocolError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

inline constexpr std::string_view protocolVersion = "rt1";

// Worker to controller, once, when connected.
struct HelloMessage {
    std::string name;
};

// Controller to worker: render columns [x, x + width) and rows [y, y + height)
// of scene at imageWidth x imageHeight.
struct JobMessage {
    int id;
    std::string scene;
    int imageWidth;
    int imageHeight;
    int x;
    int y;
    int width;
    int height;
};

// Worker to controller: the job's pixels, 8-bit RGB row by row from the top-left.
struct ResultMessage {
    int id;
    int width;
    int height;
    std::uint32_t checksum;
    std::vector<unsigned char> pixels;
};

// Worker to controller: the job could not be rendered.
struct FailMessage {
    int id;
    std::string reason;
};

using Message = std::variant<HelloMessage, JobMessage, ResultMessage, FailMessage>;

std::string encode(const Message& message);

// Builds a RESULT for job id from a rendered tile, with its checksum.
ResultMessage makeResult(int id, const Image& tile);

// True if the result has width * height pixels and they match its checksum.
bool intact(const ResultMessage& result);

// 32-bit FNV-1a of bytes.
std::uint32_t checksum(const std::vector<unsigned char>& bytes);

// A channel as the PNG saver writes it: clamped to [0, 1], times 255, rounded.
// Throws std::invalid_argument for a non-finite channel.
unsigned char toByte(double channel);
// The pixels of an Image as 8-bit RGB, and back (byte / 255).
std::vector<unsigned char> toRgb8(const Image& image);
// Throws std::invalid_argument if pixels does not hold width * height pixels.
Image fromRgb8(const std::vector<unsigned char>& pixels, int width, int height);

// Turns bytes, as they arrive in any number of pieces, back into messages.
class MessageReader {
public:
    // Lines longer than this, and tiles larger than maxTilePixels, are refused.
    static constexpr std::size_t maxLineLength = 1024;
    static constexpr long long maxTilePixels = 4096LL * 4096LL;

    void feed(const char* data, std::size_t size);
    void feed(std::string_view data) { feed(data.data(), data.size()); }

    // The next complete message, or nothing until more bytes are fed.
    // Throws ProtocolError for malformed input; the reader is then unusable.
    std::optional<Message> next();

private:
    std::string _buffer;
    std::size_t _start = 0;
    std::optional<ResultMessage> _pendingResult; // header read, waiting for pixels
};
