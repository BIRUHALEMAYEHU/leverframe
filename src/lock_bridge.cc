#include "leverframe/lock_bridge.hpp"

namespace leverframe {

void LockBridge::clear() { last_lock_id_ = 0; }

Error LockBridge::prepare_slot(TrackLocking& locks, U32 lock_id, U16 slot_bytes) {
  auto* e = locks.find_mut(lock_id);
  if (!e) {
    Error er = locks.apply_event(lock_id, 0, ByteView());
    if (!er.ok()) return er;
    e = locks.find_mut(lock_id);
  }
  if (!e) return err(Status::BadRoute, "lock prepare");
  U16 n = slot_bytes ? slot_bytes : 1;
  e->blob.assign(static_cast<size_t>(n), 0);
  last_lock_id_ = lock_id;
  return ok();
}

Error LockBridge::stamp_route_bits(TrackLocking& locks, U32 lock_id,
                                   ByteView marks) {
  auto* e = locks.find_mut(lock_id);
  if (!e) return err(Status::BadRoute, "lock stamp");
  // Writes the full mark stream into the lock blob. Callers are expected to
  // have prepared a slot that matches interlocking route width.
  for (size_t i = 0; i < marks.size; ++i) {
    e->blob[i] = marks.data[i];
  }
  last_lock_id_ = lock_id;
  return ok();
}

}  // namespace leverframe
