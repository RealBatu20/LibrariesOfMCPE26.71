#pragma once
#include "core/Image.hpp"
#include "effect/SkinLayout.hpp"
#include <optional>
#include <string>

namespace camo {

struct BlockTextures {
  std::string id;  // stable block identity, including its variant
  Image side, top, bottom;
};

struct LiquidSettings {
  float riseSeconds{.65f};
  float meltSeconds{.55f};
  float waveHeight{1.5f};   // model pixels
  float dripLength{9.f};    // model pixels
  float edgeGlow{.35f};     // 0..1
  float strength{1.f};      // 0..1, how completely the block hides the skin
  bool hideOverlay{true};   // fold the hat and jacket layers into the block
};

// Turns the local player's skin into block textures and back. Each change
// starts from the pixels on screen, so interrupting one never causes a jump.
class LiquidTransition {
public:
  enum class Phase { Normal, Rising, Camouflaged, Melting };

  bool setSkin(Image skin, bool slimArms);
  void setSettings(const LiquidSettings &settings);

  // block == nullptr means the player is not camouflaged on anything.
  void update(bool sneaking, const BlockTextures *block, float deltaSeconds);

  [[nodiscard]] Phase phase() const { return mPhase; }
  [[nodiscard]] const Image &frame() const { return mFrame; }
  // True once after every update that changed the pixels.
  [[nodiscard]] bool takeDirty();

private:
  void begin(Phase phase);
  void compose();
  [[nodiscard]] Image paintBlock(const BlockTextures &block) const;

  LiquidSettings mSettings;
  Image mSkin, mFrom, mTarget, mFrame;
  std::vector<SkinTexel> mLayout;
  std::optional<BlockTextures> mBlock;
  Phase mPhase{Phase::Normal};
  float mElapsed{}, mClock{};
  bool mDirty{};
};

} // namespace camo
