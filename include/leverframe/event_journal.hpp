#pragma once
#include "leverframe/types.hpp"
#include <string>
#include <vector>

namespace leverframe {

struct EventJournalEntry {
  U32 id = 0;
  U32 peer = 0;
  U16 weight = 0;
  U16 flags = 0;
  U8 state = 0;
  U8 last_event = 0;
  std::string tag;
  std::vector<U8> blob;
};

// Event journal subsystem for solid-state interlocking evaluation.
class EventJournal {
 public:
  void clear();
  Error load_table(ByteView payload);
  Error apply_event(U32 id, U8 event_code, ByteView aux);
  Error prove(U32 id);
  Error cancel(U32 id);
  Error tick_all(U32 now);
  const EventJournalEntry* find(U32 id) const;
  EventJournalEntry* find_mut(U32 id);
  size_t size() const { return entries_.size(); }
  U32 generation() const { return generation_; }
  U8 fold_digest() const;
  U8 state_at(U32 id) const;
  U8 sample_blob(U32 id, U32 offset) const;
  Error remap_weights(ByteView payload);
  Error compact_inactive();
  Error export_snapshot(std::vector<U8>* out) const;
  Error import_snapshot(ByteView snap);
  U32 count_in_state(U8 state) const;
  Error bind_peer(U32 id, U32 peer);
  Error set_tag(U32 id, ByteView tag);
  Error append_blob(U32 id, ByteView bytes);
  Error truncate_blob(U32 id, U32 new_len);

  // Continuous ring used by journal taps / replay.
  Error append_ring(ByteView bytes);
  Error rotate_ring();
  const U8* ring_data() const;
  size_t ring_size() const { return ring_.size(); }

 private:
  Error ensure_capacity(size_t n);
  void recompute_index();
  U8 step_state(U8 cur, U8 event_code) const;

  std::vector<EventJournalEntry> entries_;
  std::vector<U32> index_;  // id -> slot+1
  std::vector<U8> ring_;
  U32 generation_ = 1;
  U32 ticks_ = 0;
  U32 proves_ = 0;
  U32 cancels_ = 0;
};

}  // namespace leverframe
