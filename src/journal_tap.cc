#include "leverframe/journal_tap.hpp"

namespace leverframe {

void JournalTap::clear() {
  coil_ = nullptr;
  coil_len_ = 0;
  coil_id_ = 0;
}

Error JournalTap::attach_coil(RelayLadder& relays, U32 coil_id) {
  auto* e = relays.find_mut(coil_id);
  if (!e) {
    Error er = relays.apply_event(coil_id, 0, ByteView());
    if (!er.ok()) return er;
    e = relays.find_mut(coil_id);
  }
  if (!e) return err(Status::BadRoute, "coil attach");
  if (e->blob.size() < 4) {
    static const U8 kCoil[4] = {0x43, 0x4F, 0x49, 0x4C};
    Error er = relays.append_blob(coil_id, ByteView(kCoil, 4));
    if (!er.ok()) return er;
    e = relays.find_mut(coil_id);
    if (!e) return err(Status::BadRoute, "coil pad");
  }
  coil_ = e->blob.data();
  coil_len_ = e->blob.size();
  coil_id_ = coil_id;
  return ok();
}

U8 JournalTap::replay_coil_byte(U32 offset) const {
  if (!coil_) return 0;
  if (offset >= coil_len_) offset = 0;
  return coil_[offset];
}

}  // namespace leverframe
