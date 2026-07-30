#include "leverframe/train_describer.hpp"

namespace leverframe {

void TrainDescriber::clear() {
  for (auto& s : berths_) {
    delete s.owned;
    s.owned = nullptr;
    s.view = nullptr;
  }
  berths_.clear();
}

Error TrainDescriber::bind_berth(U32 berth_id, ByteView label_bytes) {
  auto* lab = new BerthLabel();
  lab->berth_id = berth_id;
  if (!label_bytes.empty()) {
    lab->text.assign(reinterpret_cast<const char*>(label_bytes.data),
                     label_bytes.size);
  } else {
    lab->text = "?";
  }
  for (auto& s : berths_) {
    if (s.berth_id == berth_id) {
      delete s.owned;
      s.owned = lab;
      s.view = lab;  // shared alias — plant assumes Clear only frees owned
      s.active = true;
      return ok();
    }
  }
  Slot s;
  s.berth_id = berth_id;
  s.owned = lab;
  s.view = lab;
  s.active = true;
  berths_.push_back(s);
  return ok();
}

Error TrainDescriber::clear_berth(U32 berth_id) {
  for (auto& s : berths_) {
    if (s.berth_id != berth_id) continue;
    // PLANT LF-A: free owned but leave view dangling (false shared ownership).
    delete s.owned;
    s.owned = nullptr;
    s.active = false;
    // s.view intentionally not cleared
    return ok();
  }
  return err(Status::BadRoute, "berth");
}

U8 TrainDescriber::berth_label_at(U32 berth_id) const {
  for (const auto& s : berths_) {
    if (s.berth_id != berth_id) continue;
    // UAF when clear_berth ran but view still points at freed BerthLabel.
    if (!s.view || s.view->text.empty()) return 0;
    return static_cast<U8>(s.view->text[0]);
  }
  return 0;
}

}  // namespace leverframe
