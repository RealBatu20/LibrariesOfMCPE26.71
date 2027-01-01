#include "ui/ConfigScreen.hpp"
#include <algorithm>
#include <cmath>

namespace camo {
namespace {
constexpr int kRow = 20, kGap = 24, kColumn = 150, kHeader = 33, kHandle = 8;
constexpr Rgba kWhite{255, 255, 255, 255}, kGrey{160, 160, 160, 255}, kYellow{255, 255, 160, 255};
} // namespace

ConfigScreen::ConfigScreen(Callbacks callbacks)
    : mCallbacks(std::move(callbacks)), mTheme(JavaTheme::builtin()) {}

void ConfigScreen::setTheme(JavaTheme theme, bool fromJar) {
  mTheme = std::move(theme);
  mFromJar = fromJar;
  ++mGeneration;  // the launcher never replaces an image id, so use fresh ones
}

void ConfigScreen::open(const Settings &settings) {
  mSettings = settings;
  mOpen = true;
  mPressed = mPointer = -1;
  layout();
}

void ConfigScreen::close() {
  if (!mOpen) return;
  mOpen = false;
  mPressed = mPointer = -1;
  mCallbacks.save();
}

void ConfigScreen::layout() {
  mWidgets.clear();
  const int left = mWidth / 2 - 155, right = mWidth / 2 + 5;
  const auto ms = [](int v) { return std::to_string(v) + " ms"; };
  const auto percent = [](int v) { return std::to_string(v) + "%"; };
  const auto pixels = [](int v) { return v ? std::to_string(v) + " px" : std::string("OFF"); };
  const auto tenths = [](int v) {
    return v ? std::to_string(v / 10) + "." + std::to_string(v % 10) + " px" : std::string("OFF");
  };
  int cell = 0;
  auto place = [&](Widget w) {
    w.x = cell % 2 ? right : left;
    w.y = kHeader + 8 + cell / 2 * kGap;
    w.w = kColumn;
    ++cell;
    mWidgets.push_back(std::move(w));
  };
  auto toggle = [&](const char *label, bool Settings::*flag) {
    Widget w;
    w.kind = Widget::Kind::Toggle;
    w.label = label;
    w.flag = flag;
    place(std::move(w));
  };
  auto slider = [&](const char *label, int Settings::*number, int low, int high, int step,
                    std::function<std::string(int)> format) {
    Widget w;
    w.kind = Widget::Kind::Slider;
    w.label = label;
    w.number = number;
    w.low = low;
    w.high = high;
    w.step = step;
    w.format = std::move(format);
    place(std::move(w));
  };
  auto action = [&](const char *label, std::function<void()> press) {
    Widget w;
    w.kind = Widget::Kind::Action;
    w.label = label;
    w.press = std::move(press);
    return w;
  };
  toggle("Camouflage", &Settings::enabled);
  toggle("Hide Skin Layers", &Settings::hideSkinLayers);
  slider("Rise Time", &Settings::riseMs, 100, 2000, 50, ms);
  slider("Melt Time", &Settings::meltMs, 100, 2000, 50, ms);
  slider("Wave Height", &Settings::waveTenths, 0, 50, 5, tenths);
  slider("Drip Length", &Settings::dripPixels, 0, 20, 1, pixels);
  slider("Liquid Edge", &Settings::edgeGlowPercent, 0, 100, 5, percent);
  slider("Block Strength", &Settings::strengthPercent, 10, 100, 5, percent);
  place(action(mFromJar ? "Change client.jar..." : "Load client.jar...",
               [this] { mCallbacks.importJar(); }));
  place(action("Reset to Defaults", [this] {
    mSettings = Settings{};
    mCallbacks.changed(mSettings);
    mCallbacks.save();
  }));
  Widget done = action("Done", [this] { close(); });
  done.w = 200;
  done.x = mWidth / 2 - 100;
  done.y = mHeight - 27;
  mWidgets.push_back(std::move(done));
}

void ConfigScreen::slide(const Widget &w, float guiX) {
  const float t = std::clamp((guiX - float(w.x) - kHandle / 2.f) / float(w.w - kHandle), 0.f, 1.f);
  const int steps = (w.high - w.low) / w.step;
  const int value = w.low + int(std::lround(t * float(steps))) * w.step;
  if (mSettings.*w.number == value) return;
  mSettings.*w.number = value;
  mCallbacks.changed(mSettings);
}

bool ConfigScreen::touch(Touch kind, int pointer, float x, float y) {
  if (!mOpen) return false;
  const float gx = x / float(mScale), gy = y / float(mScale);
  auto inside = [&](const Widget &w) {
    return gx >= float(w.x) && gx < float(w.x + w.w) && gy >= float(w.y) && gy < float(w.y + kRow);
  };
  if (kind == Touch::Down) {
    if (mPressed >= 0) return true;
    for (std::size_t i = 0; i < mWidgets.size(); ++i)
      if (inside(mWidgets[i])) {
        mPressed = int(i);
        mPointer = pointer;
        if (mWidgets[i].kind == Widget::Kind::Slider) slide(mWidgets[i], gx);
      }
    return true;
  }
  if (mPressed < 0 || pointer != mPointer) return true;
  const Widget widget = mWidgets[std::size_t(mPressed)];  // press() may rebuild the list
  const bool slider = widget.kind == Widget::Kind::Slider;
  if (kind == Touch::Move) {
    if (slider) slide(widget, gx);
    return true;
  }
  mPressed = mPointer = -1;
  if (slider) {
    mCallbacks.save();
  } else if (kind == Touch::Up && inside(widget)) {
    if (widget.kind == Widget::Kind::Toggle) {
      mSettings.*widget.flag = !(mSettings.*widget.flag);
      mCallbacks.changed(mSettings);
      mCallbacks.save();
    } else {
      widget.press();
    }
  }
  return true;
}

const std::string &ConfigScreen::useImage(const std::string &key,
                                          const std::function<Image()> &make) {
  const auto [it, fresh] =
      mKnownImages.insert("camouflaging/" + std::to_string(mGeneration) + "/" + key);
  if (fresh) mCallbacks.image(*it, make());
  return *it;
}

std::vector<UiDraw> ConfigScreen::draw(float surfaceWidth, float surfaceHeight) {
  std::vector<UiDraw> out;
  if (!mOpen || surfaceWidth < 1.f || surfaceHeight < 1.f) return out;
  // Java's automatic GUI scale: the largest that still leaves 320x240.
  mScale = std::max(1, int(std::min(surfaceWidth / 320.f, surfaceHeight / 240.f)));
  mWidth = int(std::ceil(surfaceWidth / float(mScale)));
  mHeight = int(std::ceil(surfaceHeight / float(mScale)));
  layout();

  const float s = float(mScale);
  auto image = [&](const std::string &key, int x, int y, int w, int h,
                   const std::function<Image()> &make) {
    out.push_back({UiDraw::Kind::Image, float(x) * s, float(y) * s, float(w) * s, float(h) * s,
                   useImage(key, make), kWhite, 0.f});
  };
  auto centred = [&](const std::string &text, int x, int y, Rgba colour) {
    if (mTheme.font.empty()) {
      out.push_back({UiDraw::Kind::Text, float(x) * s, float(y + 8) * s, 0, 0, text, colour, 9.f * s});
      return;
    }
    const int width = mTheme.textWidth(text);
    const char tone = colour == kWhite ? 'w' : colour == kGrey ? 'g' : 'y';
    image(std::string("text/") + tone + "/" + text, x - width / 2, y, std::max(1, width + 1), 9,
          [&] { return mTheme.renderText(text, colour); });
  };
  const std::string size = std::to_string(mWidth) + "x" + std::to_string(mHeight);
  const int footer = mHeight - kHeader;
  image("background/" + size, 0, 0, mWidth, mHeight,
        [&] { return tile(mTheme.background, mWidth, mHeight); });
  image("header/" + size, 0, kHeader - 2, mWidth, 2,
        [&] { return tile(mTheme.headerSeparator, mWidth, 2); });
  image("footer/" + size, 0, footer, mWidth, 2,
        [&] { return tile(mTheme.footerSeparator, mWidth, 2); });
  centred("Camouflaging", mWidth / 2, 12, kWhite);

  for (std::size_t i = 0; i < mWidgets.size(); ++i) {
    const Widget &w = mWidgets[i];
    const bool hot = int(i) == mPressed;
    std::string label = w.label;
    if (w.kind == Widget::Kind::Slider) {
      const int value = mSettings.*w.number;
      label += ": " + w.format(value);
      image("slider/" + std::to_string(w.w), w.x, w.y, w.w, kRow,
            [&] { return nineSlice(mTheme.slider, 3, w.w, kRow); });
      const float t = float(value - w.low) / float(w.high - w.low);
      image(hot ? "handle_hot" : "handle", w.x + int(t * float(w.w - kHandle)), w.y, kHandle, kRow,
            [&] { return nineSlice(hot ? mTheme.sliderHandleHighlighted : mTheme.sliderHandle, 3,
                                   kHandle, kRow); });
    } else {
      if (w.kind == Widget::Kind::Toggle) label += mSettings.*w.flag ? ": ON" : ": OFF";
      image((hot ? "button_hot/" : "button/") + std::to_string(w.w), w.x, w.y, w.w, kRow,
            [&] { return nineSlice(hot ? mTheme.buttonHighlighted : mTheme.button, 3, w.w, kRow); });
    }
    centred(label, w.x + w.w / 2, w.y + 6, hot ? kYellow : kWhite);
  }
  if (!mNotice.empty()) centred(mNotice, mWidth / 2, footer - 12, kGrey);
  return out;
}

} // namespace camo
