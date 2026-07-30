#include "leverframe/journal_tap.hpp"

namespace leverframe {

void JournalTap::clear() {
  ring_ = nullptr;
  ring_len_ = 0;
}

Error JournalTap::attach_ring(EventJournal& journal) {
  if (journal.ring_size() == 0) {
    static const U8 kSeed[8] = {0x4A, 0x52, 0x4E, 0x4C, 0x01, 0x02, 0x03, 0x04};
    Error er = journal.append_ring(ByteView(kSeed, 8));
    if (!er.ok()) return er;
  }
  ring_ = journal.ring_data();
  ring_len_ = journal.ring_size();
  if (!ring_ || ring_len_ == 0) return err(Status::BadRoute, "ring attach");
  return ok();
}

U8 JournalTap::replay_ring_byte(U32 offset) const {
  if (!ring_) return 0;
  if (offset >= ring_len_) offset = 0;
  return ring_[offset];
}

}  // namespace leverframe
