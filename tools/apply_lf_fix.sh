#!/usr/bin/env bash
# Apply one LF fix onto a clean planted tree (run from leverframe/).
set -euo pipefail
ID="${1:?usage: apply_lf_fix.sh A|B|C|D|E|F}"

case "$ID" in
A)
  # Multifile: train_describer.{hpp,cc} + session.cc
  python3 - <<'PY'
from pathlib import Path

hpp = Path("include/leverframe/train_describer.hpp")
t = hpp.read_text()
if "void release_view" not in t:
    t = t.replace(
        "  std::vector<Slot> berths_;\n};",
        "  void release_view(Slot& s);\n  std::vector<Slot> berths_;\n};",
    )
    hpp.write_text(t)

cc = Path("src/train_describer.cc")
text = cc.read_text()
text = text.replace(
"""Error TrainDescriber::clear_berth(U32 berth_id) {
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
""",
"""void TrainDescriber::release_view(Slot& s) {
  s.view = nullptr;
  s.active = false;
}

Error TrainDescriber::clear_berth(U32 berth_id) {
  for (auto& s : berths_) {
    if (s.berth_id != berth_id) continue;
    delete s.owned;
    s.owned = nullptr;
    release_view(s);
    return ok();
  }
  return err(Status::BadRoute, "berth");
}

U8 TrainDescriber::berth_label_at(U32 berth_id) const {
  for (const auto& s : berths_) {
    if (s.berth_id != berth_id) continue;
    if (!s.active || !s.owned || s.owned->text.empty()) return 0;
    return static_cast<U8>(s.owned->text[0]);
  }
  return 0;
}
""")
cc.write_text(text)

sess = Path("src/session.cc")
st = sess.read_text()
st = st.replace(
"""    Error e = describer_.clear_berth(id);
    if (!e.ok()) return e;
    // Touch label after clear — crash site for LF-A when harness digests.
    last_digest_ ^= describer_.berth_label_at(id);
    return ok();
""",
"""    Error e = describer_.clear_berth(id);
    if (!e.ok()) return e;
    // Safe after clear_berth nulls the view/owned pair.
    last_digest_ ^= describer_.berth_label_at(id);
    return ok();
""")
sess.write_text(st)
print("applied A")
PY
  ;;
B)
  python3 - <<'PY'
from pathlib import Path

# New helper header introduced by the fix (multifile).
Path("include/leverframe/cascade_sizing.hpp").write_text("""#pragma once
#include "leverframe/types.hpp"

namespace leverframe {

inline size_t cascade_slab_bytes(U16 signal_count, U16 fanout) {
  U16 fo = fanout ? fanout : 1;
  return static_cast<size_t>(signal_count) * static_cast<size_t>(fo);
}

}  // namespace leverframe
""")

ag = Path("src/aspect_graph.cc")
t = ag.read_text()
if '#include "leverframe/cascade_sizing.hpp"' not in t:
    t = t.replace('#include "leverframe/aspect_graph.hpp"\n',
                  '#include "leverframe/aspect_graph.hpp"\n#include "leverframe/cascade_sizing.hpp"\n')
t = t.replace(
"""  // PLANT LF-B: allocates only signal_count bytes, ignores fanout expansion.
  // cascade_write then writes signal_count * fanout bytes → heap overflow write.
  slab_.assign(static_cast<size_t>(signal_count_), 0);
""",
"""  slab_.assign(cascade_slab_bytes(signal_count_, fanout_), 0);
""")
t = t.replace(
"""  size_t need = static_cast<size_t>(signal_count_) * static_cast<size_t>(fanout_);
  size_t n = aspects.size < need ? aspects.size : need;
  for (size_t i = 0; i < n; ++i) {
    slab_[i] = aspects.data[i];  // OOB write when need > slab_.size()
  }
""",
"""  size_t need = cascade_slab_bytes(signal_count_, fanout_);
  if (need > slab_.size()) need = slab_.size();
  size_t n = aspects.size < need ? aspects.size : need;
  for (size_t i = 0; i < n; ++i) {
    slab_[i] = aspects.data[i];
  }
""")
ag.write_text(t)

sess = Path("src/session.cc")
st = sess.read_text()
if "cascade_slab_bytes" not in st:
    st = st.replace('#include "leverframe/session.hpp"\n',
                    '#include "leverframe/session.hpp"\n#include "leverframe/cascade_sizing.hpp"\n')
st = st.replace(
"""  U16 sc = read_u16(body.data);
  U16 fo = read_u16(body.data + 2);
  Error e = aspects_.prepare_cascade(sc, fo);
  if (!e.ok()) return e;
  return aspects_.cascade_write(ByteView(body.data + 4, body.size - 4));
""",
"""  U16 sc = read_u16(body.data);
  U16 fo = read_u16(body.data + 2);
  if (body.size < 4u + cascade_slab_bytes(sc, fo)) {
    return err(Status::Truncated, "aspect body");
  }
  Error e = aspects_.prepare_cascade(sc, fo);
  if (!e.ok()) return e;
  return aspects_.cascade_write(ByteView(body.data + 4, body.size - 4));
""")
sess.write_text(st)
print("applied B")
PY
  ;;
C)
  python3 - <<'PY'
from pathlib import Path

cc = Path("src/approach_lock.cc")
t = cc.read_text()
t = t.replace(
"""void ApproachLock::emergency_cancel() {
  // PLANT LF-C: free owned tag, leave tag_view_ dangling, leave timer armed.
  delete tag_owned_;
  tag_owned_ = nullptr;
  live_ = false;
  // tag_view_ + timer_id_ deliberately retained
}
""",
"""void ApproachLock::emergency_cancel() {
  if (wheel_ && timer_id_) {
    wheel_->cancel(timer_id_);
    timer_id_ = 0;
  }
  delete tag_owned_;
  tag_owned_ = nullptr;
  tag_view_ = nullptr;
  live_ = false;
}
""")
cc.write_text(t)

tw = Path("src/timer_wheel.cc")
tt = tw.read_text()
# Strengthen cancel_cookie used by session emergency path.
if "c.fn = nullptr" not in tt:
    tt = tt.replace(
"""void TimerWheel::cancel_cookie(void* cookie) {
  for (auto& c : cbs_) {
    if (c.cookie == cookie) c.armed = false;
  }
}
""",
"""void TimerWheel::cancel_cookie(void* cookie) {
  for (auto& c : cbs_) {
    if (c.cookie == cookie) {
      c.armed = false;
      c.fn = nullptr;
      c.cookie = nullptr;
    }
  }
}
""")
    tw.write_text(tt)

sess = Path("src/session.cc")
st = sess.read_text()
st = st.replace(
"""Error InterlockSession::on_emergency(ByteView body) {
  (void)body;
  approach_->emergency_cancel();
  return ok();
}
""",
"""Error InterlockSession::on_emergency(ByteView body) {
  (void)body;
  timers_.cancel_cookie(approach_.get());
  approach_->emergency_cancel();
  return ok();
}
""")
sess.write_text(st)
print("applied C")
PY
  ;;
D)
  python3 - <<'PY'
from pathlib import Path

Path("include/leverframe/tlv_bounds.hpp").write_text("""#pragma once
#include "leverframe/types.hpp"
#include <algorithm>

namespace leverframe {

inline size_t clamp_tlv_len(U16 claimed, size_t outer) {
  return std::min(static_cast<size_t>(claimed), outer);
}

}  // namespace leverframe
""")

pm = Path("src/point_machine.cc")
t = pm.read_text()
if "tlv_bounds" not in t:
    t = t.replace('#include "leverframe/point_machine.hpp"\n',
                  '#include "leverframe/point_machine.hpp"\n#include "leverframe/tlv_bounds.hpp"\n')
t = t.replace(
"""  last_.payload = ByteView(wire.data + 8, last_.outer_len);
  return ok();
}

Error PointMachine::decode_command_payload(const PointCommand& cmd,
                                           std::vector<U8>* out) {
  if (!out) return err(Status::BadTlv, "out");
  out->clear();
  // PLANT LF-D: trusts inner_claimed over outer_len → OOB read past payload.
  size_t n = cmd.inner_claimed;
  const U8* p = cmd.payload.data;
  for (size_t i = 0; i < n; ++i) {
    out->push_back(p[i]);
  }
  return ok();
}
""",
"""  last_.payload = ByteView(wire.data + 8, last_.outer_len);
  if (last_.inner_claimed > last_.outer_len) {
    return err(Status::BadTlv, "inner>outer");
  }
  return ok();
}

Error PointMachine::decode_command_payload(const PointCommand& cmd,
                                           std::vector<U8>* out) {
  if (!out) return err(Status::BadTlv, "out");
  out->clear();
  size_t n = clamp_tlv_len(cmd.inner_claimed, cmd.payload.size);
  const U8* p = cmd.payload.data;
  for (size_t i = 0; i < n; ++i) {
    out->push_back(p[i]);
  }
  return ok();
}
""")
pm.write_text(t)

sess = Path("src/session.cc")
st = sess.read_text()
if "tlv_bounds" not in st:
    st = st.replace('#include "leverframe/session.hpp"\n',
                    '#include "leverframe/session.hpp"\n#include "leverframe/tlv_bounds.hpp"\n')
# soft touch: keep on_point but rely on ingest rejection
sess.write_text(st)
print("applied D")
PY
  ;;
E)
  python3 - <<'PY'
from pathlib import Path

# Helper for safe unlink
Path("include/leverframe/window_unlink.hpp").write_text("""#pragma once
#include "leverframe/timetable_slot.hpp"

namespace leverframe {

inline void unlink_window(TimetableWindow*& head, TimetableWindow* w) {
  if (!w) return;
  if (w->prev) w->prev->next = w->next;
  else head = w->next;
  if (w->next) w->next->prev = w->prev;
  w->next = nullptr;
  w->prev = nullptr;
}

}  // namespace leverframe
""")

cc = Path("src/timetable_slot.cc")
t = cc.read_text()
if "window_unlink" not in t:
    t = t.replace('#include "leverframe/timetable_slot.hpp"\n',
                  '#include "leverframe/timetable_slot.hpp"\n#include "leverframe/window_unlink.hpp"\n')
t = t.replace(
"""Error TimetableSlot::drop_route(U32 slot_id) {
  TimetableWindow* w = head_;
  while (w) {
    if (w->slot_id == slot_id) {
      // PLANT LF-E: free the node without unlinking from intrusive list.
      // Neighbors keep next/prev pointing at freed TimetableWindow.
      if (w == head_) {
        // Even head_: leave head_ dangling after delete (worst plant).
        // Milder plant: only free non-head and leave links — more realistic.
      }
      w->unlinked = true;
      delete w;
      if (count_) --count_;
      return ok();
    }
    w = w->next;
  }
  return err(Status::BadRoute, "slot");
}
""",
"""Error TimetableSlot::drop_route(U32 slot_id) {
  TimetableWindow* w = head_;
  while (w) {
    TimetableWindow* next = w->next;
    if (w->slot_id == slot_id) {
      unlink_window(head_, w);
      delete w;
      if (count_) --count_;
      return ok();
    }
    w = next;
  }
  return err(Status::BadRoute, "slot");
}
""")
cc.write_text(t)

sess = Path("src/session.cc")
st = sess.read_text()
st = st.replace(
"""    Error e = timetable_.drop_route(slot);
    if (!e.ok()) return e;
    last_digest_ ^= timetable_.walk_active_windows(0);
    return ok();
""",
"""    Error e = timetable_.drop_route(slot);
    if (!e.ok()) return e;
    // Walker only sees still-linked windows after unlink_window.
    last_digest_ ^= timetable_.walk_active_windows(0);
    return ok();
""")
sess.write_text(st)
print("applied E")
PY
  ;;
F)
  python3 - <<'PY'
from pathlib import Path

Path("include/leverframe/stride_sync.hpp").write_text("""#pragma once
#include "leverframe/track_circuit.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

inline void sync_circuit_stride(TrackCircuit& circuit, U32 stride) {
  circuit.refresh_stride(stride);
}

}  // namespace leverframe
""")

tc = Path("src/track_circuit.cc")
t = tc.read_text()
t = t.replace(
"""void TrackCircuit::truncate_storage(U32 new_count, U32 storage_stride) {
  sample_count_ = new_count;
  U32 ss = storage_stride ? storage_stride : 1;
  // PLANT LF-F: shrink heap storage to the remapped geometry, but do not update
  // cached_stride_. Later sample_at_offset uses the stale stride → OOB read.
  // Must release capacity — resize-down alone leaves the old allocation live.
  std::vector<U8> shrunk(static_cast<size_t>(new_count) * ss + 8, 0);
  size_t copy_n = shrunk.size() < bitmap_.size() ? shrunk.size() : bitmap_.size();
  for (size_t i = 0; i < copy_n; ++i) shrunk[i] = bitmap_[i];
  bitmap_.swap(shrunk);
}

U8 TrackCircuit::sample_at_offset(U32 sample_index) const {
  // PLANT LF-F: uses cached_stride_ without checking layout_gen_ against the
  // live LayoutTable. After remap shrinks stride/count, index*stride OOB-reads.
  size_t off = static_cast<size_t>(sample_index) * cached_stride_;
  return bitmap_[off];
}
""",
"""void TrackCircuit::truncate_storage(U32 new_count, U32 storage_stride) {
  sample_count_ = new_count;
  U32 ss = storage_stride ? storage_stride : 1;
  cached_stride_ = ss;
  std::vector<U8> shrunk(static_cast<size_t>(new_count) * ss + 8, 0);
  size_t copy_n = shrunk.size() < bitmap_.size() ? shrunk.size() : bitmap_.size();
  for (size_t i = 0; i < copy_n; ++i) shrunk[i] = bitmap_[i];
  bitmap_.swap(shrunk);
}

U8 TrackCircuit::sample_at_offset(U32 sample_index) const {
  size_t off = static_cast<size_t>(sample_index) * cached_stride_;
  if (off >= bitmap_.size()) return 0;
  return bitmap_[off];
}
""")
tc.write_text(t)

sess = Path("src/session.cc")
st = sess.read_text()
if "stride_sync" not in st:
    st = st.replace('#include "leverframe/session.hpp"\n',
                    '#include "leverframe/session.hpp"\n#include "leverframe/stride_sync.hpp"\n')
st = st.replace(
"""    circuit_.note_layout_generation(layout_.generation());
    circuit_.truncate_storage(row->sample_count, row->sample_stride);
""",
"""    circuit_.note_layout_generation(layout_.generation());
    circuit_.truncate_storage(row->sample_count, row->sample_stride);
    sync_circuit_stride(circuit_, row->sample_stride);
""")
sess.write_text(st)
print("applied F")
PY
  ;;
*)
  echo "unknown id $ID" >&2
  exit 1
  ;;
esac
