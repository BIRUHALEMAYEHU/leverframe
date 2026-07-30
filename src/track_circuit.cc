#include "leverframe/track_circuit.hpp"

namespace leverframe {

void TrackCircuit::clear() {
  circuit_id_ = 0;
  cached_stride_ = 4;
  sample_count_ = 0;
  layout_gen_ = 0;
  bitmap_.clear();
}

Error TrackCircuit::bind(U32 circuit_id, U32 stride, U32 sample_count) {
  circuit_id_ = circuit_id;
  cached_stride_ = stride ? stride : 1;
  sample_count_ = sample_count;
  bitmap_.assign(static_cast<size_t>(sample_count) * cached_stride_ + 8, 0);
  return ok();
}

Error TrackCircuit::write_bitmap(ByteView bits) {
  if (bits.empty()) return err(Status::Truncated, "bitmap");
  size_t n = bits.size;
  if (n > bitmap_.size()) n = bitmap_.size();
  for (size_t i = 0; i < n; ++i) bitmap_[i] = bits.data[i];
  return ok();
}

void TrackCircuit::refresh_stride(U32 stride) {
  cached_stride_ = stride ? stride : 1;
  size_t need = static_cast<size_t>(sample_count_) * cached_stride_ + 8;
  if (bitmap_.size() < need) bitmap_.resize(need, 0);
}

void TrackCircuit::truncate_storage(U32 new_count, U32 storage_stride) {
  sample_count_ = new_count;
  U32 ss = storage_stride ? storage_stride : 1;
  // PLANT LF-F: shrink heap storage to the remapped geometry, but do not update
  // cached_stride_. Later sample_at_offset uses the stale stride → OOB read.
  // Must release capacity — resize-down alone leaves the old allocation live.
  std::vector<U8> shrunk(static_cast<size_t>(new_count) * ss + 8, 0);
  size_t copy_n = shrunk.size() < bitmap_.size() ? shrunk.size() : bitmap_.size();
  for (size_t i = 0; i < copy_n; ++i) shrunk[i] = bitmap_[i];
  bitmap_.swap(shrunk);
}

U8 TrackCircuit::sample_at_offset(U32 sample_index) const {
  // PLANT LF-F: uses cached_stride_ without checking layout_gen_ against the
  // live LayoutTable. After remap shrinks stride/count, index*stride OOB-reads.
  size_t off = static_cast<size_t>(sample_index) * cached_stride_;
  return bitmap_[off];
}

}  // namespace leverframe
