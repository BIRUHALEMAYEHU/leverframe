#pragma once

#include "leverframe/layout_table.hpp"
#include "leverframe/types.hpp"
#include <vector>

namespace leverframe {

// Occupancy bitmap for one track circuit. LF-F: remaps can leave stride stale.
class TrackCircuit {
 public:
  void clear();
  Error bind(U32 circuit_id, U32 stride, U32 sample_count);
  Error write_bitmap(ByteView bits);
  // Reads one sample byte using cached stride — must track layout generation.
  U8 sample_at_offset(U32 sample_index) const;
  U32 circuit_id() const { return circuit_id_; }
  U32 layout_generation() const { return layout_gen_; }
  void note_layout_generation(U32 g) { layout_gen_ = g; }
  U32 cached_stride() const { return cached_stride_; }
  // Called after layout remap when this circuit's stride changes.
  void refresh_stride(U32 stride);
  // Resizes storage using storage_stride but leaves cached_stride_ unchanged.
  void truncate_storage(U32 new_count, U32 storage_stride);

 private:
  U32 circuit_id_ = 0;
  U32 cached_stride_ = 4;
  U32 sample_count_ = 0;
  U32 layout_gen_ = 0;
  std::vector<U8> bitmap_;
};

}  // namespace leverframe
