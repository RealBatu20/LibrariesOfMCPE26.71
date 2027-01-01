#include "mod/LauncherUi.hpp"
#include "mod/ButtonArt.hpp"
#include <cstring>
#include <pl/Input.hpp>
#include <pl/ModMenu.hpp>

namespace camo {
namespace {
constexpr const char *kModule = "camouflaging.main";
constexpr const char *kButton = "camouflaging.settings_button";
constexpr int kAndroidKeyBack = 4;
// Hides Levi's own keycap behind this mod's art; zero would mean "use the preset".
constexpr std::uint32_t kInvisible = 0x01000000;

void registerImage(const std::string &id, const Image &image) {
  // The launcher copies these bytes straight into a premultiplied bitmap.
  std::vector<unsigned char> bytes;
  bytes.reserve(image.pixels.size() * 4);
  for (const Rgba p : image.pixels)
    for (const int v : {int(p.r) * p.a / 255, int(p.g) * p.a / 255, int(p.b) * p.a / 255, int(p.a)})
      bytes.push_back(static_cast<unsigned char>(v));
  (void)pl::modmenu::registerImage(id, bytes, image.width, image.height);
}
} // namespace

LauncherUi::LauncherUi(pl::mod::NativeMod &self)
    : mSelf(self), mScreen({[this](const Settings &s) { if (mConfig) mConfig->value() = s; },
                            [this] { save(); }, [this] { importJar(); }, registerImage}) {}

bool LauncherUi::load() {
  const std::lock_guard lock(mMutex);
  mConfig.emplace();
  if (!mConfig->load()) {
    mSelf.getLogger().error("Could not load the configuration");
    mConfig.reset();
    return false;
  }
  normalize(mConfig->value());
  std::string error;
  if (std::filesystem::exists(mSelf.getDataDir() / "client.jar") && !loadTheme(error))
    mSelf.getLogger().warn("Using built-in textures: {}", error);
  return true;
}

bool LauncherUi::enable() {
  const std::lock_guard lock(mMutex);
  if (!mInputRegistered) {  // the SDK has no unregister, so mEnabled gates these
    pl::input::registerTouchCallback([this](const pl::input::TouchEvent &e) {
      return onTouch(e.action, e.pointerId, e.x, e.y);
    });
    pl::input::registerKeyCallback([this](const pl::input::KeyEvent &e) {
      const std::lock_guard keyLock(mMutex);
      if (!mEnabled || !mScreen.isOpen() || e.keyCode != kAndroidKeyBack) return false;
      if (!e.isKeyDown) toggleScreen();
      return true;
    });
    mInputRegistered = true;
  }
  // The launcher needs a module to own the button. It has no options there:
  // every setting lives in this mod's own screen.
  if (!pl::modmenu::ModuleBuilder(kModule, "Camouflaging")
           .modId(mSelf.getId())
           .description("Tap the Camouflaging button in game to change its settings.")
           .defaultEnabled(true)
           .hideInHudEditor()
           .registerModule())
    return false;

  pl::modmenu::ButtonInfo button;
  button.buttonId = kButton;
  button.moduleId = kModule;
  button.displayName = "Camouflaging";
  button.modId = mSelf.getId();
  button.behavior = pl::modmenu::ButtonBehavior::Hold;  // swaps the art while pressed
  // 1:1 of the launcher's own 56dp default, which the HUD Editor can change.
  button.widthScale = button.heightScale = 1.f;
  button.normalBgColor = button.activeBgColor = button.borderColor = kInvisible;
  button.iconFormat = pl::modmenu::ButtonIconFormat::Png;
  button.iconData.assign(std::begin(kButtonBeforePng), std::end(kButtonBeforePng));
  button.activeIconData.assign(std::begin(kButtonAfterPng), std::end(kButtonAfterPng));
  button.onEvent = [this](std::string_view, pl::modmenu::ButtonEvent event, float) {
    if (event == pl::modmenu::ButtonEvent::Up) toggleScreen();
  };
  mEnabled = pl::modmenu::registerButton(button);
  if (!mEnabled) pl::modmenu::unregisterModule(kModule);
  return mEnabled;
}

void LauncherUi::disable() {
  const std::lock_guard lock(mMutex);
  if (!mEnabled) return;
  mScreen.close();
  present();
  mEnabled = false;
  pl::modmenu::unregisterButton(kButton);
  pl::modmenu::unregisterModule(kModule);
}

Settings LauncherUi::settings() const {
  const std::lock_guard lock(mMutex);
  return mConfig ? mConfig->value() : Settings{};
}

void LauncherUi::toggleScreen() {
  const std::lock_guard lock(mMutex);
  if (!mEnabled) return;
  if (mScreen.isOpen()) {
    mScreen.close();
  } else {
    mScreen.setNotice("");
    mScreen.open(settings());
  }
  present();
}

bool LauncherUi::onTouch(int action, int pointer, float x, float y) {
  const std::lock_guard lock(mMutex);
  if (!mEnabled || !mScreen.isOpen()) return false;
  using Touch = ConfigScreen::Touch;
  const Touch kind = action == 0 || action == 5   ? Touch::Down
                     : action == 1 || action == 6 ? Touch::Up
                     : action == 2                ? Touch::Move
                                                  : Touch::Cancel;
  const bool taken = mScreen.touch(kind, pointer, x, y);
  present();
  return taken;
}

void LauncherUi::importJar() {
  const bool asked = pl::input::openDocument("*/*", [this](const pl::input::DocumentResult &r) {
    const std::lock_guard lock(mMutex);
    if (r.success) onJarPicked(r.path);
    else if (!r.error.empty()) mScreen.setNotice("Could not open that file");
    present();
  });
  if (!asked) mScreen.setNotice("The file picker is not available");
}

void LauncherUi::onJarPicked(const std::filesystem::path &picked) {
  // Check the new jar before it replaces one that works.
  std::string error;
  auto theme = JavaTheme::fromClientJar(picked, error);
  if (!theme) {
    mScreen.setNotice(error);
    return;
  }
  std::error_code code;
  std::filesystem::create_directories(mSelf.getDataDir(), code);
  const auto target = mSelf.getDataDir() / "client.jar";
  auto partial = target;
  partial += ".tmp";
  std::filesystem::copy_file(picked, partial, std::filesystem::copy_options::overwrite_existing, code);
  if (!code) std::filesystem::rename(partial, target, code);
  mScreen.setTheme(std::move(*theme), true);
  mScreen.setNotice(code ? "Loaded, but could not be saved for next time" : "Java textures loaded");
}

bool LauncherUi::loadTheme(std::string &error) {
  auto theme = JavaTheme::fromClientJar(mSelf.getDataDir() / "client.jar", error);
  if (theme) mScreen.setTheme(std::move(*theme), true);
  return theme.has_value();
}

void LauncherUi::save() {
  if (!mConfig) return;
  normalize(mConfig->value());
  if (!mConfig->save()) mSelf.getLogger().warn("Could not save the configuration");
}

void LauncherUi::present() {
  const auto surface = pl::modmenu::getHudSurfaceSize();
  std::vector<pl::modmenu::DrawCommand> commands;
  for (const UiDraw &d : mScreen.draw(surface.width, surface.height)) {
    pl::modmenu::DrawCommand c;
    const bool image = d.kind == UiDraw::Kind::Image;
    c.type = image ? pl::modmenu::DrawCommandType::Image : pl::modmenu::DrawCommandType::Text;
    c.x = d.x;
    c.y = d.y;
    c.w = image ? d.w : -2.f;  // -2 centres text on x
    c.h = d.h;
    c.size = d.size;
    c.color = std::uint32_t(d.colour.a) << 24 | std::uint32_t(d.colour.r) << 16 |
              std::uint32_t(d.colour.g) << 8 | d.colour.b;
    (image ? c.imageId : c.text) = d.value;
    commands.push_back(std::move(c));
  }
  pl::modmenu::submitDrawCommands(kModule, commands);
}

} // namespace camo
