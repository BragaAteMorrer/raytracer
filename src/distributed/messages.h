#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

// The farm's messages, as data (docs/adr/0012-render-farm.md). How they are
// written on the wire is protocol.h's business, not theirs.

// Malformed input: the peer is broken and the connection should be dropped.
class ProtocolError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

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
