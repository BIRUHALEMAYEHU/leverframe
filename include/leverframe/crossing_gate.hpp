#pragma once

#include "leverframe/types.hpp"
#include <vector>

namespace leverframe {

// Crossing index built from balise identity telegrams.
class CrossingGate {
 public:
  void clear();
  // alloc_slots sizes the index; claimed_count drives how many ids are loaded.
  Error build_index_map(U16 alloc_slots, U16 claimed_count, ByteView id_bytes);
  U8 index_at(U16 slot) const;
  U16 alloc_slots() const { return alloc_slots_; }
  U16 claimed() const { return claimed_; }
  size_t map_size() const { return map_.size(); }

 private:
  std::vector<U32> map_;
  U16 alloc_slots_ = 0;
  U16 claimed_ = 0;
};

}  // namespace leverframe
