#include "leverframe/aspect_bridge.hpp"

namespace leverframe {

void AspectBridge::clear() {
  signal_id_ = 0;
  lamp_offset_ = 0;
  bound_ = false;
}

Error AspectBridge::bind_endpoint(SignalHead& heads, U32 signal_id,
                                  U32 lamp_offset) {
  auto* e = heads.find_mut(signal_id);
  if (!e) {
    Error er = heads.apply_event(signal_id, 0, ByteView());
    if (!er.ok()) return er;
    e = heads.find_mut(signal_id);
  }
  if (!e) return err(Status::BadRoute, "aspect bind");
  // Ensure lamp bank is wide enough at bind time.
  while (e->blob.size() <= lamp_offset) {
    static const U8 kFill[4] = {0x41, 0x53, 0x50, 0x54};
    Error er = heads.append_blob(signal_id, ByteView(kFill, 4));
    if (!er.ok()) return er;
    e = heads.find_mut(signal_id);
    if (!e) return err(Status::BadRoute, "aspect pad");
  }
  signal_id_ = signal_id;
  lamp_offset_ = lamp_offset;
  bound_ = true;
  return ok();
}

U8 AspectBridge::endpoint_lamp_byte(const SignalHead& heads) const {
  if (!bound_) return 0;
  const auto* e = heads.find(signal_id_);
  if (!e) return 0;
  return e->blob[lamp_offset_];
}

}  // namespace leverframe
