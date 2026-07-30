#include "leverframe/lock_bridge.hpp"

namespace leverframe {

void LockBridge::clear() {
  pinned_ = nullptr;
  pinned_len_ = 0;
  lock_id_ = 0;
}

Error LockBridge::arm_from_lock(TrackLocking& locks, U32 lock_id) {
  auto* e = locks.find_mut(lock_id);
  if (!e) {
    Error er = locks.apply_event(lock_id, 0, ByteView());
    if (!er.ok()) return er;
    e = locks.find_mut(lock_id);
  }
  if (!e) return err(Status::BadRoute, "lock arm");
  if (e->blob.size() < 8) {
    static const U8 kPad[8] = {0x4C, 0x4F, 0x43, 0x4B, 0x01, 0x02, 0x03, 0x04};
    Error er = locks.append_blob(lock_id, ByteView(kPad, 8));
    if (!er.ok()) return er;
    e = locks.find_mut(lock_id);
    if (!e) return err(Status::BadRoute, "lock pad");
  }
  pinned_ = e->blob.data();
  pinned_len_ = e->blob.size();
  lock_id_ = lock_id;
  return ok();
}

U8 LockBridge::read_locked_byte(U32 offset) const {
  if (!pinned_) return 0;
  if (offset >= pinned_len_) offset = 0;
  return pinned_[offset];
}

}  // namespace leverframe
