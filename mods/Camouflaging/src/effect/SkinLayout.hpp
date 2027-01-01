#pragma once
#include <vector>

namespace camo {

enum class SkinFace : unsigned char { Side, Top, Bottom };

// Where one skin texel sits on the player's body, in model pixels.
struct SkinTexel {
  int x{}, y{};        // position in the skin image
  float height{};      // 0 at the soles, 32 at the top of the head
  float around{};      // 0..1 around the body part, drives waves and drips
  float u{}, v{};      // block-texture coordinates, 0..1
  int above{};         // texels available above this one on the same face
  SkinFace face{};
  bool overlay{};      // hat, jacket, sleeve and trouser layers
};

inline constexpr float kBodyHeight = 32.f;

// Supports square 64, 128, 256... skins. Returns nothing for other shapes.
std::vector<SkinTexel> buildSkinLayout(int width, int height, bool slimArms);

} // namespace camo
