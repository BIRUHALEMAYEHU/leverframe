#pragma once

#include "leverframe/types.hpp"
#include <memory>
#include <string>
#include <vector>

namespace leverframe {

struct BerthLabel {
  std::string text;
  U32 berth_id = 0;
};

// Train describer panel. LF-A: Clear path drops exclusive ownership while a
// peer still holds a raw pointer into the same heap label.
class TrainDescriber {
 public:
  void clear();
  Error bind_berth(U32 berth_id, ByteView label_bytes);
  Error clear_berth(U32 berth_id);
  // Returns first byte of label text for panel digest / CRC.
  U8 berth_label_at(U32 berth_id) const;
  size_t berth_count() const { return berths_.size(); }

 private:
  struct Slot {
    U32 berth_id = 0;
    BerthLabel* owned = nullptr;   // exclusive owner
    BerthLabel* view = nullptr;    // peer view — must not outlive owned
    bool active = false;
  };
  std::vector<Slot> berths_;
};

}  // namespace leverframe
