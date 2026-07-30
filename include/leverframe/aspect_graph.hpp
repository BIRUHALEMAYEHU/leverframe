#pragma once

#include "leverframe/types.hpp"
#include <vector>

namespace leverframe {

// Aspect cascade slab. LF-B: codec under-sizes write buffer vs cascade fanout.
class AspectGraph {
 public:
  void clear();
  Error prepare_cascade(U16 signal_count, U16 fanout_hint);
  // Writes aspect bytes into cascade slab — fanout can exceed allocated size.
  Error cascade_write(ByteView aspects);
  U8 peek(U32 index) const;
  size_t capacity() const { return slab_.size(); }

 private:
  std::vector<U8> slab_;
  U16 signal_count_ = 0;
  U16 fanout_ = 1;
};

}  // namespace leverframe
