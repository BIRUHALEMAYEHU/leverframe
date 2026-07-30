#pragma once

#include "leverframe/event_journal.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

// Journal-side tap onto the event journal ring for replay digests.
class JournalTap {
 public:
  void clear();
  Error attach_ring(EventJournal& journal);
  U8 replay_ring_byte(U32 offset) const;
  bool attached() const { return ring_ != nullptr; }

 private:
  const U8* ring_ = nullptr;
  size_t ring_len_ = 0;
};

}  // namespace leverframe
