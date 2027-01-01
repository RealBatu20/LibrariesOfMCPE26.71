#pragma once
#include "core/Settings.hpp"
#include "ui/JavaTheme.hpp"
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace camo {

struct UiDraw {
  enum class Kind { Image, Text };
  Kind kind{};
  float x{}, y{}, w{}, h{};
  std::string value;     // image id, or the text itself
  Rgba colour{255, 255, 255, 255};
  float size{};          // text height in screen pixels
};

// A Java Edition style options screen: title, two columns, Done at the bottom.
// Holds no launcher types, so it runs unchanged in the host tests.
class ConfigScreen {
public:
  struct Callbacks {
    std::function<void(const Settings &)> changed;   // live preview while dragging
    std::function<void()> save;                      // finger lifted, or closed
    std::function<void()> importJar;
    std::function<void(const std::string &id, const Image &)> image;  // called once per id
  };
  enum class Touch { Down, Move, Up, Cancel };

  explicit ConfigScreen(Callbacks callbacks);

  void setTheme(JavaTheme theme, bool fromJar);
  void setNotice(std::string notice) { mNotice = std::move(notice); }
  void open(const Settings &settings);
  void close();
  [[nodiscard]] bool isOpen() const { return mOpen; }
  [[nodiscard]] const Settings &settings() const { return mSettings; }

  // While open the screen takes every touch, like a Java screen does.
  bool touch(Touch kind, int pointer, float x, float y);
  [[nodiscard]] std::vector<UiDraw> draw(float surfaceWidth, float surfaceHeight);

private:
  struct Widget {
    enum class Kind { Toggle, Slider, Action } kind{};
    std::string label;
    int x{}, y{}, w{};
    bool Settings::*flag{};
    int Settings::*number{};
    int low{}, high{}, step{};
    std::function<std::string(int)> format;
    std::function<void()> press;
  };

  void layout();
  void slide(const Widget &widget, float guiX);
  const std::string &useImage(const std::string &key, const std::function<Image()> &make);

  Callbacks mCallbacks;
  JavaTheme mTheme;
  bool mFromJar{}, mOpen{};
  int mGeneration{};
  Settings mSettings;
  std::string mNotice;
  std::vector<Widget> mWidgets;
  std::set<std::string> mKnownImages;
  int mScale{1}, mWidth{320}, mHeight{240};
  int mPressed{-1}, mPointer{-1};
};

} // namespace camo
