#include "leverframe/crc32.hpp"

namespace leverframe {
namespace {

U32 table_at(U32 idx) {
  U32 c = idx;
  for (int k = 0; k < 8; ++k) {
    c = (c & 1u) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
  }
  return c;
}

}  // namespace

U32 crc32_update(U32 crc, const U8* data, size_t n) {
  crc = ~crc;
  for (size_t i = 0; i < n; ++i) {
    U32 idx = (crc ^ data[i]) & 0xFFu;
    crc = table_at(idx) ^ (crc >> 8);
  }
  return ~crc;
}

U32 crc32_bytes(const U8* data, size_t n) { return crc32_update(0, data, n); }

U32 crc32_view(ByteView v) {
  if (v.empty()) return 0;
  return crc32_bytes(v.data, v.size);
}

}  // namespace leverframe
