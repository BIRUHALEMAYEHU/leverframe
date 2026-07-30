#pragma once

#include "leverframe/track_locking.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

// Bridges section-prove traffic to live track-locking blobs.
class LockBridge {
 public:
  void clear();
  Error arm_from_lock(TrackLocking& locks, U32 lock_id);
  // Reads a byte from the armed lock blob for panel/prove digests.
  U8 read_locked_byte(U32 offset) const;
  bool armed() const { return pinned_ != nullptr; }
  U32 lock_id() const { return lock_id_; }

 private:
  const U8* pinned_ = nullptr;
  size_t pinned_len_ = 0;
  U32 lock_id_ = 0;
};

}  // namespace leverframe
