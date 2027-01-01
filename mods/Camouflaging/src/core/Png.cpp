#include "core/Png.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <zlib.h>

namespace camo {
namespace {
constexpr std::array<std::uint8_t, 8> kMagic{0x89, 'P', 'N', 'G', 13, 10, 26, 10};
constexpr std::uint32_t kMaxSide = 8192;

std::uint32_t be32(const std::uint8_t *p) {
  return std::uint32_t(p[0]) << 24 | std::uint32_t(p[1]) << 16 |
         std::uint32_t(p[2]) << 8 | p[3];
}
void put32(std::vector<std::uint8_t> &o, std::uint32_t v) {
  for (int s = 24; s >= 0; s -= 8) o.push_back(static_cast<std::uint8_t>(v >> s));
}
int paeth(int a, int b, int c) {
  const int p = a + b - c, pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
  return pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
}
} // namespace

std::optional<Image> decodePng(std::span<const std::uint8_t> d) {
  if (d.size() < 8 || std::memcmp(d.data(), kMagic.data(), 8) != 0) return std::nullopt;
  std::uint32_t w = 0, h = 0;
  int depth = 0, type = 0;
  std::vector<std::uint8_t> packed;
  std::vector<Rgba> palette;
  std::array<int, 3> key{-1, -1, -1};
  std::size_t pos = 8;
  while (d.size() - pos >= 12) {
    const std::uint32_t len = be32(&d[pos]);
    if (len > d.size() - pos - 12) return std::nullopt;
    const char *tag = reinterpret_cast<const char *>(&d[pos + 4]);
    const std::uint8_t *body = d.data() + pos + 8;
    if (!std::memcmp(tag, "IHDR", 4)) {
      if (len != 13 || body[12] != 0) return std::nullopt;
      w = be32(body); h = be32(body + 4); depth = body[8]; type = body[9];
    } else if (!std::memcmp(tag, "PLTE", 4)) {
      palette.clear();
      for (std::uint32_t i = 0; i + 2 < len; i += 3)
        palette.push_back({body[i], body[i + 1], body[i + 2], 255});
    } else if (!std::memcmp(tag, "tRNS", 4)) {
      if (type == 3)
        for (std::uint32_t i = 0; i < len && i < palette.size(); ++i) palette[i].a = body[i];
      else if (type == 0 && len >= 2)
        key[0] = body[0] << 8 | body[1];
      else if (type == 2 && len >= 6)
        for (int i = 0; i < 3; ++i) key[std::size_t(i)] = body[i * 2] << 8 | body[i * 2 + 1];
    } else if (!std::memcmp(tag, "IDAT", 4)) {
      packed.insert(packed.end(), body, body + len);
    } else if (!std::memcmp(tag, "IEND", 4)) {
      break;
    }
    pos += std::size_t(len) + 12;
  }
  const int channels = type == 0 || type == 3 ? 1 : type == 2 ? 3 : type == 4 ? 2 : type == 6 ? 4 : 0;
  const bool depthOk = depth == 8 || (depth == 16 && type != 3) ||
                       ((depth == 1 || depth == 2 || depth == 4) && channels == 1);
  if (!w || !h || w > kMaxSide || h > kMaxSide || !channels || !depthOk || packed.empty())
    return std::nullopt;

  const std::size_t stride = (std::size_t(w) * unsigned(channels * depth) + 7) / 8;
  const std::size_t bpp = std::size_t(std::max(1, channels * depth / 8));
  std::vector<std::uint8_t> raw((stride + 1) * h);
  uLongf rawSize = static_cast<uLongf>(raw.size());
  if (uncompress(raw.data(), &rawSize, packed.data(), static_cast<uLong>(packed.size())) != Z_OK ||
      rawSize != raw.size())
    return std::nullopt;

  for (std::uint32_t y = 0; y < h; ++y) {
    std::uint8_t *line = &raw[(stride + 1) * y + 1];
    const std::uint8_t *up = y ? line - stride - 1 : nullptr;
    const int filter = line[-1];
    if (filter > 4) return std::nullopt;
    for (std::size_t i = 0; i < stride; ++i) {
      const int a = i >= bpp ? line[i - bpp] : 0, b = up ? up[i] : 0;
      const int c = up && i >= bpp ? up[i - bpp] : 0;
      const int add = filter == 1 ? a : filter == 2 ? b : filter == 3 ? (a + b) / 2
                    : filter == 4 ? paeth(a, b, c) : 0;
      line[i] = static_cast<std::uint8_t>(line[i] + add);
    }
  }

  Image out(static_cast<int>(w), static_cast<int>(h));
  for (std::uint32_t y = 0; y < h; ++y) {
    const std::uint8_t *line = &raw[(stride + 1) * y + 1];
    auto sample = [&](std::uint32_t x, int c) -> int {
      const std::size_t n = std::size_t(x) * unsigned(channels) + unsigned(c);
      if (depth == 8) return line[n];
      if (depth == 16) return line[n * 2] << 8 | line[n * 2 + 1];
      const std::size_t bit = n * unsigned(depth);
      return line[bit / 8] >> (8 - depth - int(bit % 8)) & ((1 << depth) - 1);
    };
    auto to8 = [&](int v) {
      return static_cast<std::uint8_t>(depth == 16 ? v >> 8 : v * 255 / ((1 << depth) - 1));
    };
    for (std::uint32_t x = 0; x < w; ++x) {
      Rgba &p = out.at(int(x), int(y));
      const int s0 = sample(x, 0);
      if (type == 3) {
        if (std::size_t(s0) >= palette.size()) return std::nullopt;
        p = palette[std::size_t(s0)];
      } else if (channels <= 2) {
        const auto g = to8(s0);
        p = {g, g, g, channels == 2 ? to8(sample(x, 1)) : std::uint8_t(s0 == key[0] ? 0 : 255)};
      } else {
        const int s1 = sample(x, 1), s2 = sample(x, 2);
        const bool clear = s0 == key[0] && s1 == key[1] && s2 == key[2];
        p = {to8(s0), to8(s1), to8(s2),
             channels == 4 ? to8(sample(x, 3)) : std::uint8_t(clear ? 0 : 255)};
      }
    }
  }
  return out;
}

std::vector<std::uint8_t> encodePng(const Image &image) {
  std::vector<std::uint8_t> out(kMagic.begin(), kMagic.end());
  auto chunk = [&](const char *tag, const std::vector<std::uint8_t> &body) {
    put32(out, std::uint32_t(body.size()));
    const std::size_t start = out.size();
    out.insert(out.end(), tag, tag + 4);
    out.insert(out.end(), body.begin(), body.end());
    put32(out, std::uint32_t(crc32(0, &out[start], uInt(out.size() - start))));
  };
  std::vector<std::uint8_t> head;
  put32(head, std::uint32_t(image.width));
  put32(head, std::uint32_t(image.height));
  head.insert(head.end(), {8, 6, 0, 0, 0});
  chunk("IHDR", head);
  std::vector<std::uint8_t> raw;
  for (int y = 0; y < image.height; ++y) {
    raw.push_back(0);
    for (int x = 0; x < image.width; ++x) {
      const Rgba p = image.at(x, y);
      raw.insert(raw.end(), {p.r, p.g, p.b, p.a});
    }
  }
  uLongf size = compressBound(uLong(raw.size()));
  std::vector<std::uint8_t> body(size);
  compress2(body.data(), &size, raw.data(), uLong(raw.size()), 9);
  body.resize(size);
  chunk("IDAT", body);
  chunk("IEND", {});
  return out;
}
} // namespace camo
