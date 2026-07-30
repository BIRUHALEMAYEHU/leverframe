#pragma once

#include "leverframe/track_locking.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

// Bridges route-prove marks into track-locking slot storage.
class LockBridge {
 public:
  void clear();
  // Ensures a lock row exists and sizes its blob to slot_bytes.
  Error prepare_slot(TrackLocking& locks, U32 lock_id, U16 slot_bytes);
  // Writes prove marks into the lock blob for lock_id.
  Error stamp_route_bits(TrackLocking& locks, U32 lock_id, ByteView marks);
  U32 last_lock_id() const { return last_lock_id_; }

 private:
  U32 last_lock_id_ = 0;
};

}  // namespace leverframe
