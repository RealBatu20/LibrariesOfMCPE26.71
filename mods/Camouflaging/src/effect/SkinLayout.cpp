#include "effect/SkinLayout.hpp"
#include <cmath>

namespace camo {
namespace {
struct Part {
  int u, v, w, h, d;
  float base, left;
  bool overlay;
};
float wrap16(float value) {
  const float t = value / 16.f;
  return t - std::floor(t);
}
} // namespace

std::vector<SkinTexel> buildSkinLayout(int width, int height, bool slim) {
  if (width < 64 || width != height || width % 64 != 0) return {};
  const int k = width / 64;
  const int arm = slim ? 3 : 4;
  const Part parts[] = {
      {0, 0, 8, 8, 8, 24, 4, false},        {32, 0, 8, 8, 8, 24, 4, true},
      {16, 16, 8, 12, 4, 12, 4, false},     {16, 32, 8, 12, 4, 12, 4, true},
      {40, 16, arm, 12, 4, 12, 0, false},   {40, 32, arm, 12, 4, 12, 0, true},
      {32, 48, arm, 12, 4, 12, 12, false},  {48, 48, arm, 12, 4, 12, 12, true},
      {0, 16, 4, 12, 4, 0, 4, false},       {0, 32, 4, 12, 4, 0, 4, true},
      {16, 48, 4, 12, 4, 0, 8, false},      {0, 48, 4, 12, 4, 0, 8, true},
  };
  std::vector<SkinTexel> out;
  for (const Part &p : parts) {
    const float perimeter = float(2 * (p.w + p.d));
    for (int y = 0; y < p.h * k; ++y)
      for (int x = 0; x < 2 * (p.w + p.d) * k; ++x) {
        const float mx = (float(x) + .5f) / float(k), my = (float(y) + .5f) / float(k);
        const float h = p.base + float(p.h) - my;
        out.push_back({p.u * k + x, (p.v + p.d) * k + y, h, mx / perimeter,
                       wrap16(p.left + mx - float(p.d)), wrap16(kBodyHeight - h), y,
                       SkinFace::Side, p.overlay});
      }
    for (int cap = 0; cap < 2; ++cap)
      for (int y = 0; y < p.d * k; ++y)
        for (int x = 0; x < p.w * k; ++x) {
          const float mx = (float(x) + .5f) / float(k), my = (float(y) + .5f) / float(k);
          out.push_back({(p.u + p.d + cap * p.w) * k + x, p.v * k + y,
                         cap ? p.base : p.base + float(p.h), (float(p.d) + mx) / perimeter,
                         wrap16(p.left + mx), wrap16(my), 0,
                         cap ? SkinFace::Bottom : SkinFace::Top, p.overlay});
        }
  }
  return out;
}
} // namespace camo
