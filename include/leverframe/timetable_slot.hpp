#pragma once

#include "leverframe/types.hpp"
#include <string>
#include <vector>

namespace leverframe {

struct TimetableWindow {
  TimetableWindow* next = nullptr;
  TimetableWindow* prev = nullptr;
  U32 slot_id = 0;
  U32 start_tick = 0;
  U32 end_tick = 0;
  std::string label;
  bool unlinked = false;
};

// Intrusive active-window list. LF-E: route drop unlinks nodes that walk still
// traverses via stale next pointers.
class TimetableSlot {
 public:
  TimetableSlot() = default;
  ~TimetableSlot();
  TimetableSlot(const TimetableSlot&) = delete;
  TimetableSlot& operator=(const TimetableSlot&) = delete;

  void clear();
  Error push_window(U32 slot_id, U32 start, U32 end, ByteView label);
  // Marks window unlinked / frees node but leaves neighbors pointing at it.
  Error drop_route(U32 slot_id);
  // Walks intrusive list — UAF when a dropped node is still linked.
  U8 walk_active_windows(U32 now_tick) const;
  size_t window_count() const { return count_; }

 private:
  TimetableWindow* head_ = nullptr;
  size_t count_ = 0;
};

}  // namespace leverframe
