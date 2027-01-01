#include "core/Image.hpp"
#include <algorithm>
#include <cmath>

namespace camo {

Image Image::crop(int x, int y, int w, int h) const {
  Image out(w, h);
  for (int row = 0; row < h; ++row)
    for (int col = 0; col < w; ++col)
      if (x + col >= 0 && x + col < width && y + row >= 0 && y + row < height)
        out.at(col, row) = at(x + col, y + row);
  return out;
}

void Image::blendOver(const Image &src, int x, int y) {
  for (int row = 0; row < src.height; ++row)
    for (int col = 0; col < src.width; ++col) {
      const int dx = x + col, dy = y + row;
      if (dx < 0 || dy < 0 || dx >= width || dy >= height) continue;
      const Rgba s = src.at(col, row);
      if (s.a == 0) continue;
      Rgba &d = at(dx, dy);
      const float sa = s.a / 255.f, da = d.a / 255.f;
      const float oa = sa + da * (1.f - sa);
      auto channel = [&](float sc, float dc) {
        return static_cast<std::uint8_t>(
            std::lround((sc * sa + dc * da * (1.f - sa)) / oa));
      };
      d = {channel(s.r, d.r), channel(s.g, d.g), channel(s.b, d.b),
           static_cast<std::uint8_t>(std::lround(oa * 255.f))};
    }
}

Rgba mix(Rgba a, Rgba b, float t) {
  t = std::clamp(t, 0.f, 1.f);
  auto c = [t](int x, int y) {
    return static_cast<std::uint8_t>(std::lround(float(x) + float(y - x) * t));
  };
  return {c(a.r, b.r), c(a.g, b.g), c(a.b, b.b), c(a.a, b.a)};
}

} // namespace camo
