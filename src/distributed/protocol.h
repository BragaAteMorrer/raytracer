#pragma once

#include <string>
#include <string_view>

#include "distributed/messages.h"

// How messages are written on the wire (docs/adr/0012-render-farm.md): one
// ASCII line ending in '\n', fields separated by single spaces; a RESULT line
// is followed by its pixels. Only this file and message_reader.* know the
// format, so they are the only ones to change if the client's differs.

inline constexpr std::string_view protocolVersion = "rt1";

// The bytes of a message. Throws std::invalid_argument for a name or scene
// that is not one word, since it would break the line.
std::string encode(const Message& message);

// The message a line stands for, without its '\n'. A RESULT comes back with no
// pixels: they follow the line and are the reader's to collect.
// Throws ProtocolError for a malformed line.
Message decodeLine(std::string_view line);

// Largest tile a RESULT may announce, in pixels.
inline constexpr long long maxTilePixels = 4096LL * 4096LL;
