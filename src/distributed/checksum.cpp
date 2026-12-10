#include "distributed/checksum.h"

std::uint32_t checksum(const std::vector<unsigned char>& bytes) {
    std::uint32_t hash = 2166136261u;
    for (const unsigned char byte : bytes) {
        hash = (hash ^ byte) * 16777619u;
    }
    return hash;
}
