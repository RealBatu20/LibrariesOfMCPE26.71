#pragma once
#include "core/Image.hpp"
#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace camo {

// Minecraft Java widget art. fromClientJar() reads the player's own client.jar
// at runtime; builtin() is original art drawn by this mod. No game art ships
// with the mod.
struct JavaTheme {
  Image button, buttonHighlighted, buttonDisabled;
  Image slider, sliderHandle, sliderHandleHighlighted;
  Image background, headerSeparator, footerSeparator;
  Image font;                       // 16x16 glyph grid, empty for builtin()
  std::array<int, 128> advance{};   // in GUI pixels

  static std::optional<JavaTheme> fromClientJar(const std::filesystem::path &jar,
                                                std::string &error);
  static JavaTheme builtin();

  [[nodiscard]] int textWidth(std::string_view text) const;
  // Renders text with Java's drop shadow at one pixel per GUI pixel.
  [[nodiscard]] Image renderText(std::string_view text, Rgba colour) const;
};

// Scales like Java's nine_slice sprites: fixed corners, tiled edges and centre.
Image nineSlice(const Image &sprite, int border, int width, int height);
Image tile(const Image &sprite, int width, int height);

} // namespace camo
