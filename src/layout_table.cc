#include "leverframe/layout_table.hpp"

namespace leverframe {

void LayoutTable::clear() {
  rows_.clear();
  generation_ = 1;
}

Error LayoutTable::apply_remap(ByteView payload) {
  if (payload.size < 2) return err(Status::Truncated, "layout");
  U16 n = read_u16(payload.data);
  if (payload.size < 2u + static_cast<size_t>(n) * 10u) {
    return err(Status::Truncated, "layout rows");
  }
  rows_.clear();
  size_t off = 2;
  for (U16 i = 0; i < n; ++i) {
    CircuitLayout row;
    row.circuit_id = read_u32(payload.data + off);
    row.sample_stride = read_u16(payload.data + off + 4);
    if (row.sample_stride == 0) row.sample_stride = 1;
    row.sample_count = read_u16(payload.data + off + 6);
    row.name.assign(reinterpret_cast<const char*>(payload.data + off + 8), 2);
    rows_.push_back(row);
    off += 10;
  }
  ++generation_;
  return ok();
}

const CircuitLayout* LayoutTable::find(U32 circuit_id) const {
  for (const auto& r : rows_) {
    if (r.circuit_id == circuit_id) return &r;
  }
  return nullptr;
}

}  // namespace leverframe
