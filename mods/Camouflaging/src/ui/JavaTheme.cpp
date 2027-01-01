#include "ui/JavaTheme.hpp"
#include "core/Png.hpp"
#include "core/Zip.hpp"
#include <algorithm>

namespace camo {
namespace {
int slicePosition(int at, int size, int source, int border) {
  if (at < border) return at;
  if (at >= size - border) return source - (size - at);
  return border + (at - border) % std::max(1, source - 2 * border);
}

Image bevel(int w, int h, Rgba fill, Rgba light, Rgba dark) {
  Image out(w, h, {12, 12, 14, 255});
  for (int y = 1; y < h - 1; ++y)
    for (int x = 1; x < w - 1; ++x)
      out.at(x, y) = y == 1 || x == 1 ? light : y >= h - 3 || x == w - 2 ? dark : fill;
  return out;
}
} // namespace

Image nineSlice(const Image &s, int border, int width, int height) {
  Image out(width, height);
  const int bx = std::min({border, width / 2, s.width / 2});
  const int by = std::min({border, height / 2, s.height / 2});
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x)
      out.at(x, y) = s.at(slicePosition(x, width, s.width, bx),
                          slicePosition(y, height, s.height, by));
  return out;
}

Image tile(const Image &s, int width, int height) {
  Image out(width, height);
  for (int y = 0; y < height; ++y)
    for (int x = 0; x < width; ++x) out.at(x, y) = s.at(x % s.width, y % s.height);
  return out;
}

std::optional<JavaTheme> JavaTheme::fromClientJar(const std::filesystem::path &jar,
                                                  std::string &error) {
  const auto zip = ZipReader::open(jar);
  if (!zip) {
    error = "That file is not a readable client.jar";
    return std::nullopt;
  }
  JavaTheme theme;
  const std::string root = "assets/minecraft/textures/";
  const std::pair<const char *, Image *> wanted[] = {
      {"gui/sprites/widget/button.png", &theme.button},
      {"gui/sprites/widget/button_highlighted.png", &theme.buttonHighlighted},
      {"gui/sprites/widget/button_disabled.png", &theme.buttonDisabled},
      {"gui/sprites/widget/slider.png", &theme.slider},
      {"gui/sprites/widget/slider_handle.png", &theme.sliderHandle},
      {"gui/sprites/widget/slider_handle_highlighted.png", &theme.sliderHandleHighlighted},
      {"gui/inworld_menu_background.png", &theme.background},
      {"gui/inworld_header_separator.png", &theme.headerSeparator},
      {"gui/inworld_footer_separator.png", &theme.footerSeparator},
      {"font/ascii.png", &theme.font},
  };
  for (const auto &[name, target] : wanted) {
    const auto bytes = zip->read(root + name);
    auto image = bytes ? decodePng(*bytes) : std::nullopt;
    if (!image) {
      error = std::string("client.jar has no usable ") + name + " (use Java 1.20.5 or newer)";
      return std::nullopt;
    }
    *target = std::move(*image);
  }
  const Image &font = theme.font;
  if (font.width < 128 || font.width != font.height || font.width % 128 != 0) {
    error = "client.jar has an unexpected font size";
    return std::nullopt;
  }
  const int cell = font.width / 16, scale = cell / 8;
  for (int c = 0; c < 128; ++c) {
    int last = -1;
    for (int y = 0; y < cell; ++y)
      for (int x = 0; x < cell; ++x)
        if (font.at(c % 16 * cell + x, c / 16 * cell + y).a) last = std::max(last, x / scale);
    theme.advance[std::size_t(c)] = c == ' ' ? 4 : last + 2;
  }
  return theme;
}

JavaTheme JavaTheme::builtin() {
  JavaTheme t;
  t.button = bevel(200, 20, {104, 108, 112, 255}, {158, 164, 168, 255}, {66, 69, 74, 255});
  t.buttonHighlighted = bevel(200, 20, {106, 124, 146, 255}, {196, 214, 232, 255}, {62, 78, 98, 255});
  t.buttonDisabled = bevel(200, 20, {46, 47, 50, 255}, {56, 58, 61, 255}, {36, 37, 40, 255});
  t.slider = bevel(200, 20, {40, 42, 45, 255}, {28, 29, 32, 255}, {54, 56, 60, 255});
  t.sliderHandle = bevel(8, 20, {122, 127, 131, 255}, {176, 182, 186, 255}, {74, 78, 83, 255});
  t.sliderHandleHighlighted = bevel(8, 20, {124, 146, 170, 255}, {210, 226, 240, 255}, {70, 88, 110, 255});
  t.background = Image(16, 16, {10, 12, 14, 150});
  t.headerSeparator = Image(32, 2, {0, 0, 0, 190});
  t.footerSeparator = Image(32, 2, {255, 255, 255, 45});
  return t;
}

int JavaTheme::textWidth(std::string_view text) const {
  int width = 0;
  for (const char c : text) width += advance[static_cast<unsigned char>(c) & 127];
  return width;
}

Image JavaTheme::renderText(std::string_view text, Rgba colour) const {
  const int cell = font.width / 16, scale = std::max(1, cell / 8);
  Image out(std::max(1, textWidth(text) + 1), 9);
  const Rgba shadow{std::uint8_t(colour.r / 4), std::uint8_t(colour.g / 4),
                    std::uint8_t(colour.b / 4), colour.a};
  for (int pass = 0; pass < 2; ++pass) {
    int pen = pass == 0 ? 1 : 0;
    for (const char raw : text) {
      const int c = static_cast<unsigned char>(raw) & 127;
      for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) {
          const int dx = pen + x, dy = y + (pass == 0 ? 1 : 0);
          if (font.at(c % 16 * cell + x * scale, c / 16 * cell + y * scale).a && dx < out.width)
            out.at(dx, dy) = pass == 0 ? shadow : colour;
        }
      pen += advance[std::size_t(c)];
    }
  }
  return out;
}

} // namespace camo
