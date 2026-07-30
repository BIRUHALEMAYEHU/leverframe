#include "leverframe/timer_wheel.hpp"

namespace leverframe {

void TimerWheel::clear() {
  cbs_.clear();
  now_ = 0;
  next_id_ = 1;
}

size_t TimerWheel::armed_count() const {
  size_t n = 0;
  for (const auto& c : cbs_) {
    if (c.armed) ++n;
  }
  return n;
}

U32 TimerWheel::schedule(U32 delay, void* cookie, void (*fn)(void*)) {
  TimerCallback c;
  c.id = next_id_++;
  c.fire_at = now_ + (delay ? delay : 1);
  c.cookie = cookie;
  c.fn = fn;
  c.armed = true;
  cbs_.push_back(c);
  return c.id;
}

void TimerWheel::cancel(U32 id) {
  for (auto& c : cbs_) {
    if (c.id == id) c.armed = false;
  }
}

void TimerWheel::cancel_cookie(void* cookie) {
  for (auto& c : cbs_) {
    if (c.cookie == cookie) c.armed = false;
  }
}

void TimerWheel::advance(U32 ticks) {
  now_ += ticks;
  for (auto& c : cbs_) {
    if (!c.armed || !c.fn) continue;
    if (c.fire_at <= now_) {
      c.armed = false;
      c.fn(c.cookie);
    }
  }
}

}  // namespace leverframe
