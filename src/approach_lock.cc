#include "leverframe/approach_lock.hpp"

namespace leverframe {

ApproachLock::~ApproachLock() {
  if (wheel_ && timer_id_) wheel_->cancel(timer_id_);
  delete tag_owned_;
  tag_owned_ = nullptr;
  tag_view_ = nullptr;
}

void ApproachLock::timer_thunk(void* cookie) {
  auto* self = static_cast<ApproachLock*>(cookie);
  if (self) self->on_timer_fire();
}

void ApproachLock::arm(TimerWheel* wheel, U32 delay, U32 route_id, ByteView tag) {
  if (wheel_ && timer_id_) wheel_->cancel(timer_id_);
  delete tag_owned_;
  tag_owned_ = new std::string();
  if (!tag.empty()) {
    tag_owned_->assign(reinterpret_cast<const char*>(tag.data), tag.size);
  } else {
    *tag_owned_ = "AL";
  }
  tag_view_ = tag_owned_;
  wheel_ = wheel;
  route_id_ = route_id;
  live_ = true;
  timer_id_ = wheel_->schedule(delay, this, &ApproachLock::timer_thunk);
}

void ApproachLock::emergency_cancel() {
  // PLANT LF-C: free owned tag, leave tag_view_ dangling, leave timer armed.
  delete tag_owned_;
  tag_owned_ = nullptr;
  live_ = false;
  // tag_view_ + timer_id_ deliberately retained
}

void ApproachLock::on_timer_fire() {
  // UAF read through dangling tag_view_ after emergency_cancel.
  volatile U8 sink = static_cast<U8>((*tag_view_)[0]);
  (void)sink;
  timer_id_ = 0;
}

U8 ApproachLock::tag_first() const {
  if (!tag_view_ || tag_view_->empty()) return 0;
  return static_cast<U8>((*tag_view_)[0]);
}

}  // namespace leverframe
