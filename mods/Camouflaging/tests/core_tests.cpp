#include "core/Png.hpp"
#include "effect/LiquidTransition.hpp"
#include "ui/ConfigScreen.hpp"
#include <cstdio>
#include <fstream>
#include <map>

using namespace camo;

static int failures = 0;
#define CHECK(x) \
  do { if (!(x)) { ++failures; std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); } } while (0)

namespace {
constexpr float kFrame = 1.f / 60.f;
const Rgba kSkin{200, 120, 90, 255}, kStone{90, 90, 95, 255}, kGold{240, 200, 40, 255};

BlockTextures block(const char *id, Rgba c) {
  return {id, Image(16, 16, c), Image(16, 16, c), Image(16, 16, c)};
}

// Share of base-layer texels between two body heights that match a colour.
float share(const Image &frame, const std::vector<SkinTexel> &layout, Rgba c, float lo, float hi) {
  int hit = 0, all = 0;
  for (const auto &t : layout)
    if (!t.overlay && t.height >= lo && t.height <= hi) {
      ++all;
      hit += frame.at(t.x, t.y) == c;
    }
  return float(hit) / float(all);
}

void write(const std::string &path, const Image &image) {
  const auto png = encodePng(image);
  std::ofstream(path, std::ios::binary)
      .write(reinterpret_cast<const char *>(png.data()), std::streamsize(png.size()));
}

void testEffect(const std::string &out) {
  const auto layout = buildSkinLayout(64, 64, false);
  const auto stone = block("stone", kStone), gold = block("gold", kGold);
  std::map<std::pair<int, int>, int> used;
  for (const auto &t : layout) ++used[{t.x, t.y}];
  for (const auto &[at, n] : used) CHECK(n == 1);
  CHECK(buildSkinLayout(64, 32, false).empty());
  CHECK(!buildSkinLayout(128, 128, true).empty());

  LiquidSettings settings;
  settings.edgeGlow = 0.f;
  LiquidTransition fx;
  CHECK(!fx.setSkin(Image(64, 32), false));
  const Image skin(64, 64, kSkin);
  CHECK(fx.setSkin(skin, false));
  fx.setSettings(settings);
  CHECK(fx.takeDirty());
  CHECK(!fx.takeDirty());

  fx.update(false, &stone, kFrame);
  CHECK(fx.phase() == LiquidTransition::Phase::Normal && !fx.takeDirty());

  Image sheet(64 * 8, 64);
  int shot = 0;
  auto snap = [&] { sheet.blendOver(fx.frame(), 64 * shot++, 0); };
  auto run = [&](bool sneak, const BlockTextures *b, int frames) {
    for (int i = 0; i < frames; ++i) fx.update(sneak, b, kFrame);
  };
  // Rising: feet first, head last.
  run(true, &stone, 12);
  CHECK(fx.phase() == LiquidTransition::Phase::Rising);
  CHECK(share(fx.frame(), layout, kStone, 0, 6) > .95f);
  CHECK(share(fx.frame(), layout, kSkin, 27, 32) > .95f);
  snap();
  run(true, &stone, 40);
  CHECK(fx.phase() == LiquidTransition::Phase::Camouflaged);
  CHECK(share(fx.frame(), layout, kStone, 0, 32) == 1.f);
  (void)fx.takeDirty();
  run(true, &stone, 5);
  CHECK(!fx.takeDirty());        // idle costs no uploads
  run(true, nullptr, 5);
  CHECK(fx.phase() == LiquidTransition::Phase::Camouflaged);  // mid-air keeps the last block

  // A second block flows over the first, with no flash of skin.
  run(true, &gold, 12);
  snap();
  CHECK(share(fx.frame(), layout, kGold, 0, 6) > .95f);
  CHECK(share(fx.frame(), layout, kStone, 27, 32) > .95f);
  CHECK(share(fx.frame(), layout, kSkin, 0, 32) == 0.f);
  // Changing block mid-rise continues from what is on screen.
  const Image before = fx.frame();
  fx.update(true, &stone, 0.f);
  int moved = 0;
  for (const auto &t : layout) moved += !(before.at(t.x, t.y) == fx.frame().at(t.x, t.y));
  CHECK(moved == 0);
  run(true, &stone, 50);

  // Melting starts on the first frame, clears the head first and ends exact.
  run(false, nullptr, 1);
  CHECK(fx.phase() == LiquidTransition::Phase::Melting);
  for (int i = 0; i < 4; ++i) { run(false, nullptr, 6); snap(); }
  CHECK(share(fx.frame(), layout, kSkin, 27, 32) > .95f);
  CHECK(share(fx.frame(), layout, kStone, 0, 3) > .5f);
  run(false, nullptr, 60);
  CHECK(fx.phase() == LiquidTransition::Phase::Normal);
  CHECK(fx.frame().pixels == skin.pixels);
  write(out + "/liquid.png", sheet);
}

Image rasterize(const std::vector<UiDraw> &draws, const std::map<std::string, Image> &images,
                int w, int h) {
  Image canvas(w, h, {86, 120, 74, 255});
  for (const auto &d : draws) {
    if (d.kind != UiDraw::Kind::Image) continue;
    const Image &src = images.at(d.value);
    Image scaled(int(d.w), int(d.h));
    for (int y = 0; y < scaled.height; ++y)
      for (int x = 0; x < scaled.width; ++x)
        scaled.at(x, y) = src.at(x * src.width / scaled.width, y * src.height / scaled.height);
    canvas.blendOver(scaled, int(d.x), int(d.y));
  }
  return canvas;
}

void testUi(const std::string &jar, const std::string &out) {
  std::string error;
  CHECK(!JavaTheme::fromClientJar(out + "/missing.jar", error) && !error.empty());
  auto theme = JavaTheme::fromClientJar(jar, error);
  CHECK(theme.has_value());
  if (!theme) { std::printf("%s\n", error.c_str()); return; }

  std::map<std::string, Image> images;
  int saves = 0, changes = 0, imports = 0;
  ConfigScreen screen({[&](const Settings &) { ++changes; }, [&] { ++saves; }, [&] { ++imports; },
                       [&](const std::string &id, const Image &i) {
                         CHECK(images.emplace(id, i).second);  // ids are never reused
                         CHECK(id.size() <= 160 && !i.empty());
                       }});
  using T = ConfigScreen::Touch;
  CHECK(!screen.touch(T::Down, 0, 10, 10));  // closed: the game gets the touch
  screen.open({});
  constexpr int w = 2400, h = 1080;  // GUI scale 4, 600x270
  write(out + "/gui_builtin.png", rasterize(screen.draw(w, h), images, w, h));
  screen.setTheme(*theme, true);
  write(out + "/gui.png", rasterize(screen.draw(w, h), images, w, h));
  CHECK(screen.touch(T::Down, 0, 5, 5));
  screen.touch(T::Up, 0, 5, 5);
  CHECK(screen.isOpen() && saves == 0);

  auto tap = [&](float gx, float gy) {
    screen.touch(T::Down, 1, gx * 4, gy * 4);
    (void)screen.draw(w, h);
    screen.touch(T::Up, 1, gx * 4, gy * 4);
  };
  tap(200, 50);
  CHECK(!screen.settings().enabled && saves == 1 && changes == 1);
  // Drag Rise Time to both ends; another finger must not interfere.
  screen.touch(T::Down, 1, 200 * 4, 75 * 4);
  screen.touch(T::Move, 2, 900 * 4, 75 * 4);
  screen.touch(T::Move, 1, 900 * 4, 75 * 4);
  CHECK(screen.settings().riseMs == 2000);
  screen.touch(T::Move, 1, 0, 75 * 4);
  CHECK(screen.settings().riseMs == 100);
  screen.touch(T::Up, 1, 0, 75 * 4);
  CHECK(saves == 2);
  // Sliding off a button cancels it.
  screen.touch(T::Down, 1, 200 * 4, 145 * 4);
  screen.touch(T::Up, 1, 5, 5);
  CHECK(imports == 0);
  tap(200, 145);
  CHECK(imports == 1);
  tap(400, 145);
  CHECK(screen.settings().riseMs == Settings{}.riseMs && screen.settings().enabled);
  tap(300, 255);
  CHECK(!screen.isOpen() && screen.draw(w, h).empty());

  for (const auto &[sw, sh] : {std::pair{1280, 720}, {2400, 1080}, {960, 540}, {2732, 2048}}) {
    screen.open({});
    for (const auto &d : screen.draw(float(sw), float(sh)))
      if (d.value.find("/button") != std::string::npos)
        CHECK(d.x >= 0 && d.y >= 0 && d.x + d.w <= float(sw) && d.y + d.h <= float(sh));
  }
}
} // namespace

int main(int argc, char **argv) {
  if (argc != 3) return 2;
  testEffect(argv[2]);
  testUi(argv[1], argv[2]);
  std::printf(failures ? "%d checks failed\n" : "all checks passed\n", failures);
  return failures != 0;
}
