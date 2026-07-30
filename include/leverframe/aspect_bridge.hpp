#pragma once

#include "leverframe/signal_head.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

// Ties overlap endpoints to signal-head lamp bytes.
class AspectBridge {
 public:
  void clear();
  Error bind_endpoint(SignalHead& heads, U32 signal_id, U32 lamp_offset);
  U8 endpoint_lamp_byte(const SignalHead& heads) const;
  bool bound() const { return signal_id_ != 0 || bound_; }
  U32 signal_id() const { return signal_id_; }
  U32 lamp_offset() const { return lamp_offset_; }

 private:
  U32 signal_id_ = 0;
  U32 lamp_offset_ = 0;
  bool bound_ = false;
};

}  // namespace leverframe
