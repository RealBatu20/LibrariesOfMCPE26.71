#pragma once
#include "ui/ConfigScreen.hpp"
#include <filesystem>
#include <mutex>
#include <optional>
#include <pl/Config.hpp>
#include <pl/Mod.hpp>

namespace camo {

// Owns the floating button, the settings screen and the saved settings.
class LauncherUi {
public:
  explicit LauncherUi(pl::mod::NativeMod &self);

  bool load();
  bool enable();
  void disable();
  [[nodiscard]] Settings settings() const;

private:
  void toggleScreen();
  bool onTouch(int action, int pointer, float x, float y);
  void importJar();
  void onJarPicked(const std::filesystem::path &picked);
  bool loadTheme(std::string &error);
  void save();
  void present();

  pl::mod::NativeMod &mSelf;
  // Recursive: screen callbacks run while an event already holds it.
  mutable std::recursive_mutex mMutex;
  std::optional<pl::config::ConfigFile<Settings>> mConfig;
  ConfigScreen mScreen;
  bool mEnabled{}, mInputRegistered{};
};

} // namespace camo
