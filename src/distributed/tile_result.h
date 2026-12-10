#pragma once

#include "distributed/messages.h"
#include "image/image.h"

// Building and checking the RESULT for a rendered tile.

// The RESULT for job id: the tile's pixels and their checksum.
ResultMessage makeResult(int id, const Image& tile);

// True if the result has width * height pixels and they match its checksum.
bool intact(const ResultMessage& result);
