#pragma once

#include "leverframe/types.hpp"
#include <vector>

namespace leverframe {

struct Telegram {
  MsgKind kind = MsgKind::Occupy;
  U16 seq = 0;
  ByteView body;
};

class TelegramCodec {
 public:
  Error parse_frame(ByteView frame, std::vector<Telegram>* out) const;
  static Error encode_one(MsgKind kind, U16 seq, ByteView body,
                          std::vector<U8>* out);
};

}  // namespace leverframe
