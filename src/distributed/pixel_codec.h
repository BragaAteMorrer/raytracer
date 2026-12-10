#pragma once

#include <vector>

#include "image/image.h"

// An Image as 8-bit RGB bytes, row by row from the top-left, and back.

// A channel as the PNG saver writes it: clamped to [0, 1], times 255, rounded.
// Throws std::invalid_argument for a non-finite channel.
unsigned char toByte(double channel);

std::vector<unsigned char> toRgb8(const Image& image);

// Each channel is byte / 255. Throws std::invalid_argument if pixels does not
// hold exactly width * height pixels.
Image fromRgb8(const std::vector<unsigned char>& pixels, int width, int height);
