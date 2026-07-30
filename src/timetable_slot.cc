#include "leverframe/timetable_slot.hpp"

namespace leverframe {

TimetableSlot::~TimetableSlot() { clear(); }

void TimetableSlot::clear() {
  TimetableWindow* w = head_;
  while (w) {
    TimetableWindow* n = w->next;
    delete w;
    w = n;
  }
  head_ = nullptr;
  count_ = 0;
}

Error TimetableSlot::push_window(U32 slot_id, U32 start, U32 end, ByteView label) {
  auto* w = new TimetableWindow();
  w->slot_id = slot_id;
  w->start_tick = start;
  w->end_tick = end;
  if (!label.empty()) {
    w->label.assign(reinterpret_cast<const char*>(label.data), label.size);
  } else {
    w->label = "W";
  }
  w->next = head_;
  w->prev = nullptr;
  if (head_) head_->prev = w;
  head_ = w;
  ++count_;
  return ok();
}

Error TimetableSlot::drop_route(U32 slot_id) {
  TimetableWindow* w = head_;
  while (w) {
    if (w->slot_id == slot_id) {
      w->unlinked = true;
      delete w;
      if (count_) --count_;
      return ok();
    }
    w = w->next;
  }
  return err(Status::BadRoute, "slot");
}

U8 TimetableSlot::walk_active_windows(U32 now_tick) const {
  U8 digest = 0;
  for (TimetableWindow* w = head_; w != nullptr; w = w->next) {
    if (now_tick >= w->start_tick && now_tick <= w->end_tick) {
      if (!w->label.empty()) digest ^= static_cast<U8>(w->label[0]);
    }
  }
  return digest;
}

}  // namespace leverframe
