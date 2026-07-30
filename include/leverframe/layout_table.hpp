#pragma once

#include "leverframe/types.hpp"
#include <string>
#include <vector>

namespace leverframe {

struct CircuitLayout {
  U32 circuit_id = 0;
  U32 sample_stride = 4;  // bytes between samples in occupancy bitmap
  U32 sample_count = 0;
  std::string name;
};

// Station layout table — remappable under live traffic.
class LayoutTable {
 public:
  void clear();
  Error apply_remap(ByteView payload);
  const CircuitLayout* find(U32 circuit_id) const;
  size_t size() const { return rows_.size(); }
  U32 generation() const { return generation_; }

 private:
  std::vector<CircuitLayout> rows_;
  U32 generation_ = 1;
};

}  // namespace leverframe
