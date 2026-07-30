#!/usr/bin/env python3
"""Apply one LF multifile fix. Writes LF newlines only."""
from __future__ import annotations

import sys
from pathlib import Path


def write(path: Path, text: str) -> None:
    path.write_bytes(text.replace("\r\n", "\n").replace("\r", "\n").encode("utf-8"))


def read(path: Path) -> str:
    return path.read_bytes().decode("utf-8").replace("\r\n", "\n").replace("\r", "\n")


def apply_a() -> None:
    hpp = Path("include/leverframe/train_describer.hpp")
    t = read(hpp)
    if "void release_view" not in t:
        t = t.replace(
            "  std::vector<Slot> berths_;\n};",
            "  void release_view(Slot& s);\n  std::vector<Slot> berths_;\n};",
        )
        write(hpp, t)

    cc = Path("src/train_describer.cc")
    text = read(cc)
    old = """Error TrainDescriber::clear_berth(U32 berth_id) {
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
"""
    new = """void TrainDescriber::release_view(Slot& s) {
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
"""
    if old not in text:
        raise SystemExit("LF-A: clear_berth plant block not found")
    write(cc, text.replace(old, new))

    sess = Path("src/session.cc")
    st = read(sess)
    st = st.replace(
        "    // Touch label after clear — crash site for LF-A when harness digests.\n",
        "    // Safe after clear_berth nulls the view/owned pair.\n",
    )
    write(sess, st)
    print("applied A")


def apply_b() -> None:
    write(
        Path("include/leverframe/cascade_sizing.hpp"),
        """#pragma once
#include "leverframe/types.hpp"

namespace leverframe {

inline size_t cascade_slab_bytes(U16 signal_count, U16 fanout) {
  U16 fo = fanout ? fanout : 1;
  return static_cast<size_t>(signal_count) * static_cast<size_t>(fo);
}

}  // namespace leverframe
""",
    )
    ag = Path("src/aspect_graph.cc")
    t = read(ag)
    if 'cascade_sizing.hpp' not in t:
        t = t.replace(
            '#include "leverframe/aspect_graph.hpp"\n',
            '#include "leverframe/aspect_graph.hpp"\n#include "leverframe/cascade_sizing.hpp"\n',
        )
    t = t.replace(
        """  // PLANT LF-B: allocates only signal_count bytes, ignores fanout expansion.
  // cascade_write then writes signal_count * fanout bytes → heap overflow write.
  slab_.assign(static_cast<size_t>(signal_count_), 0);
""",
        """  slab_.assign(cascade_slab_bytes(signal_count_, fanout_), 0);
""",
    )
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
""",
    )
    write(ag, t)

    sess = Path("src/session.cc")
    st = read(sess)
    if "cascade_sizing.hpp" not in st:
        st = st.replace(
            '#include "leverframe/session.hpp"\n',
            '#include "leverframe/session.hpp"\n#include "leverframe/cascade_sizing.hpp"\n',
        )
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
""",
    )
    write(sess, st)
    print("applied B")


def apply_c() -> None:
    cc = Path("src/approach_lock.cc")
    t = read(cc)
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
""",
    )
    write(cc, t)

    tw = Path("src/timer_wheel.cc")
    tt = read(tw)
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
""",
    )
    write(tw, tt)

    sess = Path("src/session.cc")
    st = read(sess)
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
""",
    )
    write(sess, st)
    print("applied C")


def apply_d() -> None:
    write(
        Path("include/leverframe/tlv_bounds.hpp"),
        """#pragma once
#include "leverframe/types.hpp"
#include <algorithm>

namespace leverframe {

inline size_t clamp_tlv_len(U16 claimed, size_t outer) {
  return std::min(static_cast<size_t>(claimed), outer);
}

}  // namespace leverframe
""",
    )
    pm = Path("src/point_machine.cc")
    t = read(pm)
    if "tlv_bounds.hpp" not in t:
        t = t.replace(
            '#include "leverframe/point_machine.hpp"\n',
            '#include "leverframe/point_machine.hpp"\n#include "leverframe/tlv_bounds.hpp"\n',
        )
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
""",
    )
    write(pm, t)

    sess = Path("src/session.cc")
    st = read(sess)
    if "tlv_bounds.hpp" not in st:
        st = st.replace(
            '#include "leverframe/session.hpp"\n',
            '#include "leverframe/session.hpp"\n#include "leverframe/tlv_bounds.hpp"\n',
        )
    write(sess, st)
    print("applied D")


def apply_e() -> None:
    write(
        Path("include/leverframe/window_unlink.hpp"),
        """#pragma once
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
""",
    )
    cc = Path("src/timetable_slot.cc")
    t = read(cc)
    if "window_unlink.hpp" not in t:
        t = t.replace(
            '#include "leverframe/timetable_slot.hpp"\n',
            '#include "leverframe/timetable_slot.hpp"\n#include "leverframe/window_unlink.hpp"\n',
        )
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
""",
    )
    write(cc, t)

    sess = Path("src/session.cc")
    st = read(sess)
    st = st.replace(
        "    last_digest_ ^= timetable_.walk_active_windows(0);\n    return ok();\n",
        "    // Walker only sees still-linked windows after unlink_window.\n"
        "    last_digest_ ^= timetable_.walk_active_windows(0);\n    return ok();\n",
        1,
    )
    write(sess, st)
    print("applied E")


def apply_f() -> None:
    write(
        Path("include/leverframe/stride_sync.hpp"),
        """#pragma once
#include "leverframe/track_circuit.hpp"
#include "leverframe/types.hpp"

namespace leverframe {

inline void sync_circuit_stride(TrackCircuit& circuit, U32 stride) {
  circuit.refresh_stride(stride);
}

}  // namespace leverframe
""",
    )
    tc = Path("src/track_circuit.cc")
    t = read(tc)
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
""",
    )
    write(tc, t)

    sess = Path("src/session.cc")
    st = read(sess)
    if "stride_sync.hpp" not in st:
        st = st.replace(
            '#include "leverframe/session.hpp"\n',
            '#include "leverframe/session.hpp"\n#include "leverframe/stride_sync.hpp"\n',
        )
    st = st.replace(
        """    circuit_.note_layout_generation(layout_.generation());
    circuit_.truncate_storage(row->sample_count, row->sample_stride);
""",
        """    circuit_.note_layout_generation(layout_.generation());
    circuit_.truncate_storage(row->sample_count, row->sample_stride);
    sync_circuit_stride(circuit_, row->sample_stride);
""",
    )
    write(sess, st)
    print("applied F")


def main() -> None:
    id_ = sys.argv[1].upper() if len(sys.argv) > 1 else ""
    fn = {
        "A": apply_a,
        "B": apply_b,
        "C": apply_c,
        "D": apply_d,
        "E": apply_e,
        "F": apply_f,
    }.get(id_)
    if not fn:
        raise SystemExit("usage: apply_lf_fix.py A|B|C|D|E|F")
    fn()


if __name__ == "__main__":
    main()
