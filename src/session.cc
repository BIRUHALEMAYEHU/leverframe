#include "leverframe/session.hpp"

namespace leverframe {

InterlockSession::InterlockSession() {
  approach_ = std::make_unique<ApproachLock>();
}

InterlockSession::~InterlockSession() = default;

void InterlockSession::reset() {
  layout_.clear();
  circuit_.clear();
  describer_.clear();
  aspects_.clear();
  timers_.clear();
  approach_ = std::make_unique<ApproachLock>();
  points_.clear();
  timetable_.clear();
  conflicts_.clear();
  routes_.clear();
  flanks_.clear();
  axles_.clear();
  signals_.clear();
  blocks_.clear();
  crossings_.clear();
  overlaps_.clear();
  speeds_.clear();
  panel_.clear();
  journal_.clear();
  relays_.clear();
  subroutes_.clear();
  locking_.clear();
  lamps_.clear();
  balises_.clear();
  shunts_.clear();
  releasing_.clear();
  section_prove_.clear();
  ground_.clear();
  rules_.clear();
  calling_on_.clear();
  tokens_.clear();
  yard_.clear();
  buttons_.clear();
  requests_.clear();
  aspect_prove_.clear();
  occ_merge_.clear();
  circuit_group_.clear();
  berth_stack_.clear();
  lock_bridge_.clear();
  aspect_bridge_.clear();
  journal_tap_.clear();
  crossing_gate_.clear();
  last_digest_ = 0;
}

Error InterlockSession::ingest(ByteView frame) {
  std::vector<U8> issues;
  (void)validator_.audit_frame(frame, true, &issues);
  std::vector<Telegram> msgs;
  Error e = codec_.parse_frame(frame, &msgs);
  if (!e.ok()) return e;
  for (const auto& t : msgs) {
    e = dispatch(t);
    if (!e.ok()) return e;
  }
  return ok();
}

Error InterlockSession::dispatch(const Telegram& t) {
  switch (t.kind) {
    case MsgKind::Occupy:
      return on_occupy(t.body);
    case MsgKind::Clear:
      return on_clear(t.body);
    case MsgKind::AspectBurst:
      return on_aspect(t.body);
    case MsgKind::PointCmd:
      return on_point(t.body);
    case MsgKind::RouteSet:
      return on_route_set(t.body);
    case MsgKind::RouteCancel:
      return on_route_cancel(t.body);
    case MsgKind::Emergency:
      return on_emergency(t.body);
    case MsgKind::LayoutRemap:
      return on_layout_remap(t.body);
    case MsgKind::TimerTick:
      return on_timer_tick(t.body);
    case MsgKind::DescriberBind:
      return on_describer_bind(t.body);
    case MsgKind::ConflictLoad:
      return on_conflict_load(t.body);
    case MsgKind::FlankSet:
      return on_flank_set(t.body);
    case MsgKind::AxleDelta:
      return on_axle_delta(t.body);
    case MsgKind::SignalCmd:
      return on_signal_cmd(t.body);
    case MsgKind::CrossingCmd:
      return on_crossing_cmd(t.body);
    case MsgKind::PanelIndic:
      return on_panel_indic(t.body);
    case MsgKind::RelayEval:
      return on_relay_eval(t.body);
    case MsgKind::JournalAppend:
      return on_journal_append(t.body);
    case MsgKind::RouteTableLoad:
      return on_route_table_load(t.body);
    case MsgKind::RulesLoad:
      return on_rules_load(t.body);
    case MsgKind::LockBridgeArm:
      return on_lock_bridge_arm(t.body);
    case MsgKind::AspectBind:
      return on_aspect_bind(t.body);
    case MsgKind::JournalTapAttach:
      return on_journal_tap_attach(t.body);
    case MsgKind::GateBind:
      return on_gate_bind(t.body);
    case MsgKind::AspectSample:
      return on_aspect_sample(t.body);
    case MsgKind::JournalRotate:
      return on_journal_rotate(t.body);
    case MsgKind::SignalTrim:
      return on_signal_trim(t.body);
    default:
      return err(Status::BadTlv, "kind");
  }
}

Error InterlockSession::on_describer_bind(ByteView body) {
  if (body.size < 4) return err(Status::Truncated, "bind");
  U32 id = read_u32(body.data);
  return describer_.bind_berth(id, ByteView(body.data + 4, body.size - 4));
}

Error InterlockSession::on_clear(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "clear");
  U8 sub = body.data[0];
  if (sub == 0) {
    U32 id = read_u32(body.data + 1);
    Error e = describer_.clear_berth(id);
    if (!e.ok()) return e;
    last_digest_ ^= describer_.berth_label_at(id);
    return ok();
  }
  return ok();
}

Error InterlockSession::on_aspect(ByteView body) {
  if (body.size < 4) return err(Status::Truncated, "aspect");
  U16 sc = read_u16(body.data);
  U16 fo = read_u16(body.data + 2);
  Error e = aspects_.prepare_cascade(sc, fo);
  if (!e.ok()) return e;
  return aspects_.cascade_write(ByteView(body.data + 4, body.size - 4));
}

Error InterlockSession::on_point(ByteView body) {
  Error e = points_.ingest_command(body);
  if (!e.ok()) return e;
  std::vector<U8> decoded;
  e = points_.decode_command_payload(points_.last(), &decoded);
  if (!e.ok()) return e;
  if (!decoded.empty()) last_digest_ ^= decoded[0];
  return ok();
}

Error InterlockSession::on_route_set(ByteView body) {
  if (body.size < 1) return err(Status::Truncated, "route");
  if (body.data[0] == 1) {
    if (body.size < 13) return err(Status::Truncated, "tt");
    U32 slot = read_u32(body.data + 1);
    U32 st = read_u32(body.data + 5);
    U32 en = read_u32(body.data + 9);
    ByteView lab(body.data + 13, body.size - 13);
    return timetable_.push_window(slot, st, en, lab);
  }
  if (body.size < 7) return err(Status::Truncated, "approach");
  U32 route = read_u32(body.data + 1);
  U16 delay = read_u16(body.data + 5);
  ByteView tag(body.data + 7, body.size - 7);
  approach_->arm(&timers_, delay, route, tag);
  return ok();
}

Error InterlockSession::on_route_cancel(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "cancel");
  if (body.data[0] == 0) {
    U32 slot = read_u32(body.data + 1);
    Error e = timetable_.drop_route(slot);
    if (!e.ok()) return e;
    last_digest_ ^= timetable_.walk_active_windows(0);
    return ok();
  }
  return ok();
}

Error InterlockSession::on_emergency(ByteView body) {
  (void)body;
  approach_->emergency_cancel();
  return ok();
}

Error InterlockSession::on_layout_remap(ByteView body) {
  Error e = layout_.apply_remap(body);
  if (!e.ok()) return e;
  const CircuitLayout* row = layout_.find(circuit_.circuit_id());
  if (row && circuit_.circuit_id() != 0) {
    circuit_.note_layout_generation(layout_.generation());
    circuit_.truncate_storage(row->sample_count, row->sample_stride);
    if (row->sample_count > 0) {
      last_digest_ ^=
          circuit_.sample_at_offset(row->sample_count > 1 ? row->sample_count - 1
                                                          : 0);
    }
  }
  return ok();
}

Error InterlockSession::on_occupy(ByteView body) {
  if (body.size < 8) return err(Status::Truncated, "occ");
  U32 cid = read_u32(body.data);
  U16 stride = read_u16(body.data + 4);
  U16 count = read_u16(body.data + 6);
  Error e = circuit_.bind(cid, stride, count);
  if (!e.ok()) return e;
  circuit_.note_layout_generation(layout_.generation());
  if (body.size > 8) {
    e = circuit_.write_bitmap(ByteView(body.data + 8, body.size - 8));
    if (!e.ok()) return e;
  }
  if (!layout_.find(cid)) {
    std::vector<U8> seed(12, 0);
    write_u16(seed.data(), 1);
    write_u32(seed.data() + 2, cid);
    write_u16(seed.data() + 6, stride);
    write_u16(seed.data() + 8, count);
    seed[10] = 'C';
    seed[11] = '1';
    (void)layout_.apply_remap(ByteView(seed.data(), seed.size()));
    circuit_.note_layout_generation(layout_.generation());
  }
  last_digest_ ^= circuit_.sample_at_offset(0);
  (void)occ_merge_.apply_event(cid, 0, ByteView());
  return ok();
}

Error InterlockSession::on_conflict_load(ByteView body) {
  Error e = conflicts_.rebuild(body);
  if (!e.ok()) return e;
  // Probe corners of the logical matrix after rebuild.
  if (conflicts_.rows() > 0 && conflicts_.cols() > 0) {
    U16 r = static_cast<U16>(conflicts_.rows() - 1);
    U16 c = static_cast<U16>(conflicts_.cols() - 1);
    last_digest_ ^= conflicts_.probe_cell(0, 0);
    last_digest_ ^= conflicts_.probe_cell(r, c);
    last_digest_ ^= conflicts_.probe_cell(r, 0);
    last_digest_ ^= conflicts_.probe_cell(0, c);
  }
  return ok();
}

Error InterlockSession::on_flank_set(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "flank");
  U32 id = read_u32(body.data);
  U8 ev = body.data[4];
  ByteView aux(body.data + 5, body.size > 5 ? body.size - 5 : 0);
  Error e = flanks_.apply_event(id, ev, aux);
  if (!e.ok()) return e;
  last_digest_ ^= flanks_.fold_digest();
  return ok();
}

Error InterlockSession::on_axle_delta(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "axle");
  U32 id = read_u32(body.data);
  U8 ev = body.data[4];
  ByteView aux(body.data + 5, body.size > 5 ? body.size - 5 : 0);
  Error e = axles_.apply_event(id, ev, aux);
  if (!e.ok()) return e;
  last_digest_ ^= axles_.fold_digest();
  return ok();
}

Error InterlockSession::on_signal_cmd(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "signal");
  U32 id = read_u32(body.data);
  U8 ev = body.data[4];
  ByteView aux(body.data + 5, body.size > 5 ? body.size - 5 : 0);
  Error e = signals_.apply_event(id, ev, aux);
  if (!e.ok()) return e;
  last_digest_ ^= signals_.fold_digest();
  (void)aspect_prove_.apply_event(id, ev, aux);
  (void)lamps_.apply_event(id, ev, aux);
  return ok();
}

Error InterlockSession::on_crossing_cmd(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "xing");
  U32 id = read_u32(body.data);
  U8 ev = body.data[4];
  ByteView aux(body.data + 5, body.size > 5 ? body.size - 5 : 0);
  Error e = crossings_.apply_event(id, ev, aux);
  if (!e.ok()) return e;
  last_digest_ ^= crossings_.fold_digest();
  return ok();
}

Error InterlockSession::on_panel_indic(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "panel");
  U32 id = read_u32(body.data);
  U8 ev = body.data[4];
  ByteView aux(body.data + 5, body.size > 5 ? body.size - 5 : 0);
  Error e = panel_.apply_event(id, ev, aux);
  if (!e.ok()) return e;
  (void)buttons_.apply_event(id, ev, aux);
  last_digest_ ^= panel_.fold_digest();
  return ok();
}

Error InterlockSession::on_relay_eval(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "relay");
  U32 id = read_u32(body.data);
  U8 ev = body.data[4];
  ByteView aux(body.data + 5, body.size > 5 ? body.size - 5 : 0);
  Error e = relays_.apply_event(id, ev, aux);
  if (!e.ok()) return e;
  last_digest_ ^= relays_.fold_digest();
  return ok();
}

Error InterlockSession::on_journal_append(ByteView body) {
  if (body.size < 5) return err(Status::Truncated, "journal");
  U32 id = read_u32(body.data);
  U8 ev = body.data[4];
  ByteView aux(body.data + 5, body.size > 5 ? body.size - 5 : 0);
  Error e = journal_.apply_event(id, ev, aux);
  if (!e.ok()) return e;
  last_digest_ ^= journal_.fold_digest();
  return ok();
}

Error InterlockSession::on_route_table_load(ByteView body) {
  Error e = routes_.load_table(body);
  if (!e.ok()) return e;
  (void)subroutes_.load_table(body);
  (void)requests_.load_table(body);
  (void)locking_.load_table(body);
  last_digest_ ^= routes_.fold_digest();
  return ok();
}

Error InterlockSession::on_rules_load(ByteView body) {
  Error e = rules_.load_table(body);
  if (!e.ok()) return e;
  (void)overlaps_.load_table(body);
  (void)speeds_.load_table(body);
  (void)blocks_.load_table(body);
  (void)ground_.load_table(body);
  (void)calling_on_.load_table(body);
  (void)tokens_.load_table(body);
  (void)yard_.load_table(body);
  (void)releasing_.load_table(body);
  (void)section_prove_.load_table(body);
  (void)balises_.load_table(body);
  (void)shunts_.load_table(body);
  (void)circuit_group_.load_table(body);
  (void)berth_stack_.load_table(body);
  last_digest_ ^= rules_.fold_digest();
  return ok();
}

U8 InterlockSession::panel_digest() const {
  return static_cast<U8>(last_digest_ ^ panel_.fold_digest() ^
                         describer_.berth_count());
}

U8 InterlockSession::occupancy_digest() const {
  return circuit_.sample_at_offset(0);
}

U8 InterlockSession::timetable_digest(U32 now) const {
  return timetable_.walk_active_windows(now);
}

U8 InterlockSession::conflict_digest() const { return conflicts_.fold(); }

Error InterlockSession::on_lock_bridge_arm(ByteView body) {
  // lock_id u32 | slot_bytes u16 | mark bytes...
  if (body.size < 6) return err(Status::Truncated, "lock arm");
  U32 id = read_u32(body.data);
  U16 slot = read_u16(body.data + 4);
  Error e = lock_bridge_.prepare_slot(locking_, id, slot);
  if (!e.ok()) return e;
  ByteView marks(body.data + 6, body.size - 6);
  if (!marks.empty()) {
    e = lock_bridge_.stamp_route_bits(locking_, id, marks);
    if (!e.ok()) return e;
  }
  return ok();
}

Error InterlockSession::on_aspect_bind(ByteView body) {
  // signal_id u32 | lamp_offset u32
  if (body.size < 8) return err(Status::Truncated, "aspect bind");
  U32 sid = read_u32(body.data);
  U32 off = read_u32(body.data + 4);
  return aspect_bridge_.bind_endpoint(signals_, sid, off);
}

Error InterlockSession::on_signal_trim(ByteView body) {
  // signal_id u32 | new_len u16
  if (body.size < 6) return err(Status::Truncated, "signal trim");
  U32 sid = read_u32(body.data);
  U16 nlen = read_u16(body.data + 4);
  return signals_.truncate_blob(sid, nlen);
}

Error InterlockSession::on_aspect_sample(ByteView body) {
  (void)body;
  last_digest_ ^= aspect_bridge_.endpoint_lamp_byte(signals_);
  return ok();
}

Error InterlockSession::on_journal_tap_attach(ByteView body) {
  (void)body;
  return journal_tap_.attach_ring(journal_);
}

Error InterlockSession::on_journal_rotate(ByteView body) {
  (void)body;
  return journal_.rotate_ring();
}

Error InterlockSession::on_gate_bind(ByteView body) {
  // alloc_slots u16 | claimed_count u16 | id u32 * claimed
  if (body.size < 4) return err(Status::Truncated, "gate");
  U16 alloc = read_u16(body.data);
  U16 claimed = read_u16(body.data + 2);
  ByteView ids(body.data + 4, body.size - 4);
  Error e = crossing_gate_.build_index_map(alloc, claimed, ids);
  if (!e.ok()) return e;
  if (crossing_gate_.alloc_slots() > 0) {
    last_digest_ ^= crossing_gate_.index_at(0);
  }
  return ok();
}

Error InterlockSession::on_timer_tick(ByteView body) {
  U32 ticks = 1;
  if (body.size >= 2) ticks = read_u16(body.data);
  timers_.advance(ticks);
  (void)routes_.tick_all(timers_.now());
  (void)flanks_.tick_all(timers_.now());
  (void)axles_.tick_all(timers_.now());
  (void)signals_.tick_all(timers_.now());
  (void)crossings_.tick_all(timers_.now());
  (void)relays_.tick_all(timers_.now());
  // Journal taps are sampled on the interlocking tick edge.
  last_digest_ ^= journal_tap_.replay_ring_byte(0);
  return ok();
}

}  // namespace leverframe
