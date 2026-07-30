#pragma once

#include "leverframe/timer_wheel.hpp"
#include "leverframe/types.hpp"
#include <string>

namespace leverframe {

// Approach locking with delayed release timer. LF-C: emergency cancel frees
// the tag heap while TimerWheel still fires with this cookie.
class ApproachLock {
 public:
  ApproachLock() = default;
  ~ApproachLock();
  ApproachLock(const ApproachLock&) = delete;
  ApproachLock& operator=(const ApproachLock&) = delete;

  void arm(TimerWheel* wheel, U32 delay, U32 route_id, ByteView tag);
  void emergency_cancel();
  void on_timer_fire();
  U8 tag_first() const;
  U32 route_id() const { return route_id_; }
  bool live() const { return live_; }
  U32 timer_id() const { return timer_id_; }

  static void timer_thunk(void* cookie);

 private:
  TimerWheel* wheel_ = nullptr;
  U32 timer_id_ = 0;
  U32 route_id_ = 0;
  std::string* tag_owned_ = nullptr;
  std::string* tag_view_ = nullptr;  // alias — must clear with owned
  bool live_ = false;
};

}  // namespace leverframe
