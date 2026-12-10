#pragma once

#include <cstdint>
#include <vector>

// 32-bit FNV-1a of bytes: cheap, and enough to catch bytes damaged in transit.
std::uint32_t checksum(const std::vector<unsigned char>& bytes);
