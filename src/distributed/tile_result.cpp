#include "distributed/tile_result.h"

#include <utility>

#include "distributed/checksum.h"
#include "distributed/pixel_codec.h"

ResultMessage makeResult(int id, const Image& tile) {
    std::vector<unsigned char> pixels = toRgb8(tile);
    const std::uint32_t sum = checksum(pixels);
    return ResultMessage{id, tile.width(), tile.height(), sum, std::move(pixels)};
}

bool intact(const ResultMessage& result) {
    return result.width > 0 && result.height > 0 &&
           result.pixels.size() == static_cast<std::size_t>(result.width) * result.height * 3 &&
           checksum(result.pixels) == result.checksum;
}
