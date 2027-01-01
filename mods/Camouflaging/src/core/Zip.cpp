#include "core/Zip.hpp"
#include <algorithm>
#include <fstream>
#include <zlib.h>

namespace camo {
namespace {
constexpr std::uint32_t kMaxEntry = 16u << 20;
std::uint16_t le16(const std::uint8_t *p) { return std::uint16_t(p[0] | p[1] << 8); }
std::uint32_t le32(const std::uint8_t *p) {
  return std::uint32_t(le16(p)) | std::uint32_t(le16(p + 2)) << 16;
}
bool readAt(std::ifstream &in, std::uint64_t at, std::vector<std::uint8_t> &out, std::size_t n) {
  out.resize(n);
  in.clear();
  in.seekg(std::streamoff(at));
  return n == 0 || bool(in.read(reinterpret_cast<char *>(out.data()), std::streamsize(n)));
}
} // namespace

std::optional<ZipReader> ZipReader::open(const std::filesystem::path &path) {
  std::ifstream in(path, std::ios::binary | std::ios::ate);
  if (!in) return std::nullopt;
  const auto total = std::uint64_t(in.tellg());
  if (total < 22) return std::nullopt;
  std::vector<std::uint8_t> tail;
  const std::size_t n = std::size_t(std::min<std::uint64_t>(total, 65557));
  if (!readAt(in, total - n, tail, n)) return std::nullopt;
  for (std::size_t i = n - 22 + 1; i-- > 0;) {
    if (le32(&tail[i]) != 0x06054b50) continue;
    const std::size_t count = le16(&tail[i + 10]);
    const std::uint32_t size = le32(&tail[i + 12]), at = le32(&tail[i + 16]);
    if (std::uint64_t(at) + size > total) return std::nullopt;
    std::vector<std::uint8_t> dir;
    if (!readAt(in, at, dir, size)) return std::nullopt;
    ZipReader zip;
    zip.mPath = path;
    std::size_t p = 0;
    for (std::size_t e = 0; e < count; ++e) {
      if (dir.size() - p < 46 || le32(&dir[p]) != 0x02014b50) return std::nullopt;
      const std::size_t name = le16(&dir[p + 28]);
      const std::size_t skip = 46 + name + le16(&dir[p + 30]) + le16(&dir[p + 32]);
      if (dir.size() - p < skip) return std::nullopt;
      zip.mEntries[std::string(dir.begin() + std::ptrdiff_t(p + 46),
                               dir.begin() + std::ptrdiff_t(p + 46 + name))] = {
          le16(&dir[p + 10]), le32(&dir[p + 20]), le32(&dir[p + 24]), le32(&dir[p + 42]),
          le32(&dir[p + 16])};
      p += skip;
    }
    return zip;
  }
  return std::nullopt;
}

std::optional<std::vector<std::uint8_t>> ZipReader::read(const std::string &name) const {
  const auto it = mEntries.find(name);
  if (it == mEntries.end()) return std::nullopt;
  const Entry &e = it->second;
  if (e.size > kMaxEntry || e.packed > kMaxEntry) return std::nullopt;
  std::ifstream in(mPath, std::ios::binary);
  std::vector<std::uint8_t> head, packed;
  if (!in || !readAt(in, e.offset, head, 30) || le32(head.data()) != 0x04034b50) return std::nullopt;
  if (!readAt(in, std::uint64_t(e.offset) + 30 + le16(&head[26]) + le16(&head[28]), packed, e.packed))
    return std::nullopt;
  std::vector<std::uint8_t> out(e.size);
  if (e.method == 0) {
    if (e.packed != e.size) return std::nullopt;
    out = std::move(packed);
  } else if (e.method == 8) {
    z_stream z{};
    if (inflateInit2(&z, -MAX_WBITS) != Z_OK) return std::nullopt;
    std::uint8_t spare = 0;
    z.next_in = packed.data();
    z.avail_in = uInt(packed.size());
    z.next_out = out.empty() ? &spare : out.data();
    z.avail_out = uInt(out.size());
    const int status = inflate(&z, Z_FINISH);
    const bool ok = status == Z_STREAM_END && z.total_out == out.size();
    inflateEnd(&z);
    if (!ok) return std::nullopt;
  } else {
    return std::nullopt;
  }
  if (crc32(0, out.data(), uInt(out.size())) != e.crc) return std::nullopt;
  return out;
}
} // namespace camo
