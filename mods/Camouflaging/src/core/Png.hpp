#pragma once
#include "core/Image.hpp"
#include <optional>
#include <span>

namespace camo {
// Decodes non-interlaced PNGs of every colour type at 1, 2, 4, 8 or 16 bits.
std::optional<Image> decodePng(std::span<const std::uint8_t> data);
std::vector<std::uint8_t> encodePng(const Image &image);
} // namespace camo
