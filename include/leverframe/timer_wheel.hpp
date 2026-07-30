#pragma once

#include "leverframe/types.hpp"
#include <functional>
#include <vector>

namespace leverframe {

struct TimerCallback {
  U32 id = 0;
  U32 fire_at = 0;
  void* cookie = nullptr;
  void (*fn)(void*) = nullptr;
  bool armed = false;
};

// Coarse timer wheel used by approach locking.
class TimerWheel {
 public:
  void clear();
  void advance(U32 ticks);
  U32 now() const { return now_; }
  U32 schedule(U32 delay, void* cookie, void (*fn)(void*));
  void cancel(U32 id);
  void cancel_cookie(void* cookie);
  size_t armed_count() const;

 private:
  std::vector<TimerCallback> cbs_;
  U32 now_ = 0;
  U32 next_id_ = 1;
};

}  // namespace leverframe
