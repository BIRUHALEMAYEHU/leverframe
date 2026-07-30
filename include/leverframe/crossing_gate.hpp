#pragma once

#include "leverframe/balise_group.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

// Crossing side keeps a live view of a balise-group row for gate proving.
class CrossingGate {
 public:
  void clear();
  Error bind_group(BaliseGroup& balises, U32 group_id);
  U8 gate_label_byte() const;
  bool bound() const { return entry_ != nullptr; }
  U32 group_id() const { return group_id_; }

 private:
  const BaliseGroupEntry* entry_ = nullptr;
  U32 group_id_ = 0;
};

}  // namespace leverframe
