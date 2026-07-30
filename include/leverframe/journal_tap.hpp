#pragma once

#include "leverframe/relay_ladder.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

// Journal-side tap onto a relay coil image for replay digests.
class JournalTap {
 public:
  void clear();
  Error attach_coil(RelayLadder& relays, U32 coil_id);
  U8 replay_coil_byte(U32 offset) const;
  bool attached() const { return coil_ != nullptr; }
  U32 coil_id() const { return coil_id_; }

 private:
  const U8* coil_ = nullptr;
  size_t coil_len_ = 0;
  U32 coil_id_ = 0;
};

}  // namespace leverframe
