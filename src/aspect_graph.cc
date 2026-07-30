#include "leverframe/aspect_graph.hpp"

namespace leverframe {

void AspectGraph::clear() {
  slab_.clear();
  signal_count_ = 0;
  fanout_ = 1;
}

Error AspectGraph::prepare_cascade(U16 signal_count, U16 fanout_hint) {
  signal_count_ = signal_count;
  fanout_ = fanout_hint ? fanout_hint : 1;
  // PLANT LF-B: allocates only signal_count bytes, ignores fanout expansion.
  // cascade_write then writes signal_count * fanout bytes → heap overflow write.
  slab_.assign(static_cast<size_t>(signal_count_), 0);
  return ok();
}

Error AspectGraph::cascade_write(ByteView aspects) {
  if (aspects.empty()) return err(Status::Truncated, "aspects");
  size_t need = static_cast<size_t>(signal_count_) * static_cast<size_t>(fanout_);
  size_t n = aspects.size < need ? aspects.size : need;
  for (size_t i = 0; i < n; ++i) {
    slab_[i] = aspects.data[i];  // OOB write when need > slab_.size()
  }
  return ok();
}

U8 AspectGraph::peek(U32 index) const {
  if (index >= slab_.size()) return 0;
  return slab_[index];
}

}  // namespace leverframe
