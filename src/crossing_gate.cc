#include "leverframe/crossing_gate.hpp"

namespace leverframe {

void CrossingGate::clear() {
  map_.clear();
  alloc_slots_ = 0;
  claimed_ = 0;
}

Error CrossingGate::build_index_map(U16 alloc_slots, U16 claimed_count,
                                    ByteView id_bytes) {
  U16 alloc = alloc_slots ? alloc_slots : 1;
  map_.assign(static_cast<size_t>(alloc), 0);
  alloc_slots_ = alloc;
  claimed_ = claimed_count;
  size_t need = static_cast<size_t>(claimed_count) * 4u;
  if (id_bytes.size < need) return err(Status::Truncated, "gate ids");
  // Loads claimed_count identities into the index map prepared above.
  for (U16 i = 0; i < claimed_count; ++i) {
    map_[i] = read_u32(id_bytes.data + static_cast<size_t>(i) * 4u);
  }
  return ok();
}

U8 CrossingGate::index_at(U16 slot) const {
  if (slot >= map_.size()) return 0;
  return static_cast<U8>(map_[slot] & 0xFFu);
}

}  // namespace leverframe
