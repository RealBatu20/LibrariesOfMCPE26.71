#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>

namespace camo {

struct Rgba {
  std::uint8_t r{}, g{}, b{}, a{};
  friend bool operator==(const Rgba &, const Rgba &) = default;
};

// Straight-alpha RGBA8 image, row 0 at the top.
struct Image {
  int width{};
  int height{};
  std::vector<Rgba> pixels;

  Image() = default;
  Image(int w, int h, Rgba fill = {})
      : width(w), height(h),
        pixels(static_cast<std::size_t>(w) * static_cast<std::size_t>(h), fill) {}

  [[nodiscard]] bool empty() const { return pixels.empty(); }
  [[nodiscard]] Rgba &at(int x, int y) {
    return pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                  static_cast<std::size_t>(x)];
  }
  [[nodiscard]] const Rgba &at(int x, int y) const {
    return pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) +
                  static_cast<std::size_t>(x)];
  }
  [[nodiscard]] Image crop(int x, int y, int w, int h) const;
  void blendOver(const Image &src, int x, int y);
};

Rgba mix(Rgba a, Rgba b, float t);

} // namespace camo
