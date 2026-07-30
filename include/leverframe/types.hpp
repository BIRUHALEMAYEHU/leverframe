#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace leverframe {

using U8 = std::uint8_t;
using U16 = std::uint16_t;
using U32 = std::uint32_t;
using U64 = std::uint64_t;

enum class Status : U8 {
  Ok = 0,
  Truncated = 1,
  BadMagic = 2,
  Limit = 3,
  BadTlv = 4,
  BadRoute = 5,
};

struct Error {
  Status code = Status::Ok;
  const char* message = "";
  bool ok() const { return code == Status::Ok; }
};

inline Error ok() { return {}; }
inline Error err(Status c, const char* m) { return Error{c, m}; }

static constexpr U32 kWireMagic = 0x5256464Cu;  // 'LVFR' LE
static constexpr U16 kVer = 1;

enum class MsgKind : U8 {
  Occupy = 1,
  Clear = 2,
  AspectBurst = 3,
  PointCmd = 4,
  RouteSet = 5,
  RouteCancel = 6,
  Emergency = 7,
  LayoutRemap = 8,
  TimerTick = 9,
  DescriberBind = 10,
  ConflictLoad = 11,
  FlankSet = 12,
  AxleDelta = 13,
  SignalCmd = 14,
  CrossingCmd = 15,
  PanelIndic = 16,
  RelayEval = 17,
  JournalAppend = 18,
  RouteTableLoad = 19,
  RulesLoad = 20,
  LockBridgeArm = 21,
  AspectBind = 22,
  JournalTapAttach = 23,
  GateBind = 24,
  AspectSample = 25,
  JournalRotate = 26,
  SignalTrim = 27,
};

struct ByteView {
  const U8* data = nullptr;
  size_t size = 0;
  ByteView() = default;
  ByteView(const U8* p, size_t n) : data(p), size(n) {}
  bool empty() const { return size == 0 || data == nullptr; }
};

inline U16 read_u16(const U8* p) {
  return static_cast<U16>(p[0]) | (static_cast<U16>(p[1]) << 8);
}
inline U32 read_u32(const U8* p) {
  return static_cast<U32>(p[0]) | (static_cast<U32>(p[1]) << 8) |
         (static_cast<U32>(p[2]) << 16) | (static_cast<U32>(p[3]) << 24);
}
inline void write_u16(U8* p, U16 v) {
  p[0] = static_cast<U8>(v);
  p[1] = static_cast<U8>(v >> 8);
}
inline void write_u32(U8* p, U32 v) {
  p[0] = static_cast<U8>(v);
  p[1] = static_cast<U8>(v >> 8);
  p[2] = static_cast<U8>(v >> 16);
  p[3] = static_cast<U8>(v >> 24);
}

}  // namespace leverframe
