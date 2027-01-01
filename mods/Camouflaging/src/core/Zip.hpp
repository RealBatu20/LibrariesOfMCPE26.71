#pragma once
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace camo {
// Read-only ZIP/JAR access. Only the entries asked for are ever decompressed.
class ZipReader {
public:
  static std::optional<ZipReader> open(const std::filesystem::path &path);
  [[nodiscard]] std::optional<std::vector<std::uint8_t>> read(const std::string &name) const;

private:
  struct Entry {
    std::uint16_t method{};
    std::uint32_t packed{}, size{}, offset{}, crc{};
  };
  std::filesystem::path mPath;
  std::map<std::string, Entry> mEntries;
};
} // namespace camo
