#pragma once
#include "effect/LiquidTransition.hpp"
#include <algorithm>

namespace camo {

// Persisted as config/config.json. Every value is edited in the mod's own screen.
struct Settings {
  int version = 1;
  bool enabled = true;
  bool hideSkinLayers = true;
  int riseMs = 650;
  int meltMs = 550;
  int waveTenths = 15;
  int dripPixels = 9;
  int edgeGlowPercent = 35;
  int strengthPercent = 100;
};

inline void normalize(Settings &s) {
  s.version = 1;
  s.riseMs = std::clamp(s.riseMs, 100, 2000);
  s.meltMs = std::clamp(s.meltMs, 100, 2000);
  s.waveTenths = std::clamp(s.waveTenths, 0, 50);
  s.dripPixels = std::clamp(s.dripPixels, 0, 20);
  s.edgeGlowPercent = std::clamp(s.edgeGlowPercent, 0, 100);
  s.strengthPercent = std::clamp(s.strengthPercent, 10, 100);
}

inline LiquidSettings toLiquid(const Settings &s) {
  return {float(s.riseMs) / 1000.f,         float(s.meltMs) / 1000.f,
          float(s.waveTenths) / 10.f,       float(s.dripPixels),
          float(s.edgeGlowPercent) / 100.f, float(s.strengthPercent) / 100.f,
          s.hideSkinLayers};
}

} // namespace camo
