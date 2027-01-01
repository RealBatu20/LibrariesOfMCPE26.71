#include "effect/LiquidTransition.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace camo {
namespace {
constexpr float kTau = 2.f * std::numbers::pi_v<float>;

// Periodic in `around`, so waves meet cleanly at the back seam of each part.
float wave(float around, float time) {
  return .6f * std::sin(kTau * (2.f * around + 1.3f * time)) +
         .4f * std::sin(kTau * (3.f * around - .9f * time) + 1.7f);
}

float dripLag(float around) {
  const float a = .5f + .5f * std::sin(kTau * 3.f * around + .8f);
  const float b = .5f + .5f * std::sin(kTau * 7.f * around + 2.1f);
  return a * (.55f + .45f * b);
}

Rgba sample(const Image &image, float u, float v) {
  const int x = std::clamp(int(u * float(image.width)), 0, image.width - 1);
  const int y = std::clamp(int(v * float(image.height)), 0, image.height - 1);
  return image.at(x, y);
}

Rgba lighten(Rgba c, float amount) {
  if (c.a == 0) return c;
  return mix(c, Rgba{255, 255, 255, c.a}, amount);
}
} // namespace

bool LiquidTransition::setSkin(Image skin, bool slimArms) {
  auto layout = buildSkinLayout(skin.width, skin.height, slimArms);
  if (layout.empty()) return false;
  mLayout = std::move(layout);
  mSkin = std::move(skin);
  mFrame = mFrom = mSkin;
  mPhase = Phase::Normal;
  mBlock.reset();
  mElapsed = 0.f;
  mDirty = true;
  return true;
}

void LiquidTransition::setSettings(const LiquidSettings &settings) {
  mSettings = settings;
  if (mBlock && mPhase != Phase::Melting && !mSkin.empty()) {
    mTarget = paintBlock(*mBlock);
    compose();
  }
}

Image LiquidTransition::paintBlock(const BlockTextures &block) const {
  Image out = mSkin;
  for (const SkinTexel &t : mLayout) {
    Rgba &pixel = out.at(t.x, t.y);
    if (t.overlay) {
      if (mSettings.hideOverlay)
        pixel.a = static_cast<std::uint8_t>(
            std::lround(float(pixel.a) * (1.f - mSettings.strength)));
      continue;
    }
    const Image &source = t.face == SkinFace::Top      ? block.top
                          : t.face == SkinFace::Bottom ? block.bottom
                                                       : block.side;
    Rgba colour = sample(source, t.u, t.v);
    // The base skin layer is opaque, so cut-out texels keep the skin's colour.
    colour = mix(pixel, colour, float(colour.a) / 255.f * mSettings.strength);
    colour.a = 255;
    pixel = colour;
  }
  return out;
}

void LiquidTransition::begin(Phase phase) {
  mFrom = mFrame;
  mPhase = phase;
  mElapsed = 0.f;
}

void LiquidTransition::update(bool sneaking, const BlockTextures *block, float dt) {
  if (mSkin.empty()) return;
  dt = std::clamp(dt, 0.f, .1f);
  const bool usable = sneaking && block && !block->side.empty() && !block->top.empty() &&
                      !block->bottom.empty();
  if (usable) {
    if (!mBlock || mBlock->id != block->id) {
      mBlock = *block;
      mTarget = paintBlock(*mBlock);
      begin(Phase::Rising);
    }
  } else if (!sneaking && mBlock) {
    mBlock.reset();
    mTarget = mSkin;
    begin(Phase::Melting);
  }
  if (mPhase != Phase::Rising && mPhase != Phase::Melting) return;
  mElapsed += dt;
  mClock = std::fmod(mClock + dt, 10.f);
  compose();
}

void LiquidTransition::compose() {
  const bool rising = mPhase == Phase::Rising;
  if (rising || mPhase == Phase::Melting) {
    const float seconds = rising ? mSettings.riseSeconds : mSettings.meltSeconds;
    const float p = seconds > 0.f ? std::min(mElapsed / seconds, 1.f) : 1.f;
    if (p < 1.f) {
      const float eased = rising ? 1.f - (1.f - p) * (1.f - p) : p * p * .5f + p * .5f;
      const float margin = mSettings.waveHeight + 1.f;
      const float drip = rising ? 0.f : mSettings.dripLength;
      const float travel = kBodyHeight + 2.f * margin + drip;
      const int scale = mSkin.width / 64;
      for (const SkinTexel &t : mLayout) {
        const float ripple = mSettings.waveHeight * wave(t.around, mClock);
        Rgba &pixel = mFrame.at(t.x, t.y);
        // `inside` is how far the texel sits within the liquid, in model pixels.
        float inside;
        if (rising) {
          inside = eased * travel - margin + ripple - t.height;
          pixel = inside > 0.f ? mTarget.at(t.x, t.y) : mFrom.at(t.x, t.y);
        } else {
          const float top = kBodyHeight + margin - eased * travel + ripple +
                            drip * dripLag(t.around) * std::min(p * 4.f, 1.f);
          inside = top - t.height;
          // The remaining liquid slides down the face while it drains.
          const int slide = std::min(t.above, int(eased * drip * dripLag(t.around)) * scale);
          pixel = inside > 0.f ? mFrom.at(t.x, t.y - slide) : mTarget.at(t.x, t.y);
        }
        if (inside > 0.f && inside < 1.6f)
          pixel = lighten(pixel, mSettings.edgeGlow * (1.f - inside / 1.6f));
      }
      mDirty = true;
      return;
    }
    mPhase = rising ? Phase::Camouflaged : Phase::Normal;
  }
  mFrame = mTarget;
  mDirty = true;
}

bool LiquidTransition::takeDirty() { return std::exchange(mDirty, false); }

} // namespace camo
