#include "leverframe/crossing_gate.hpp"

namespace leverframe {

void CrossingGate::clear() {
  entry_ = nullptr;
  group_id_ = 0;
}

Error CrossingGate::bind_group(BaliseGroup& balises, U32 group_id) {
  auto* e = balises.find_mut(group_id);
  if (!e) {
    Error er = balises.apply_event(group_id, 0, ByteView());
    if (!er.ok()) return er;
    e = balises.find_mut(group_id);
  }
  if (!e) return err(Status::BadRoute, "gate bind");
  if (e->tag.empty()) {
    Error er = balises.set_tag(group_id, ByteView(reinterpret_cast<const U8*>("GX"), 2));
    if (!er.ok()) return er;
    e = balises.find_mut(group_id);
    if (!e) return err(Status::BadRoute, "gate tag");
  }
  entry_ = e;
  group_id_ = group_id;
  return ok();
}

U8 CrossingGate::gate_label_byte() const {
  if (!entry_ || entry_->tag.empty()) return 0;
  return static_cast<U8>(entry_->tag[0]);
}

}  // namespace leverframe
