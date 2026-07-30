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
  last_digest_ = 0;
}

Error InterlockSession::ingest(ByteView frame) {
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
    default:
      return err(Status::BadTlv, "kind");
  }
}

Error InterlockSession::on_describer_bind(ByteView body) {
  // berth_id u32 | label...
  if (body.size < 4) return err(Status::Truncated, "bind");
  U32 id = read_u32(body.data);
  return describer_.bind_berth(id, ByteView(body.data + 4, body.size - 4));
}

Error InterlockSession::on_clear(ByteView body) {
  // kind subtype: 0=berth clear u32, 1=unused
  if (body.size < 5) return err(Status::Truncated, "clear");
  U8 sub = body.data[0];
  if (sub == 0) {
    U32 id = read_u32(body.data + 1);
    Error e = describer_.clear_berth(id);
    if (!e.ok()) return e;
    // Touch label after clear — crash site for LF-A when harness digests.
    last_digest_ ^= describer_.berth_label_at(id);
    return ok();
  }
  return ok();
}

Error InterlockSession::on_aspect(ByteView body) {
  // signal_count u16 | fanout u16 | aspect bytes...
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
  // route_id u32 | delay u16 | tag...  OR timetable: flag u8=1 | slot | start | end | label
  if (body.size < 1) return err(Status::Truncated, "route");
  if (body.data[0] == 1) {
    // timetable window: flag | slot u32 | start u32 | end u32 | label
    if (body.size < 13) return err(Status::Truncated, "tt");
    U32 slot = read_u32(body.data + 1);
    U32 st = read_u32(body.data + 5);
    U32 en = read_u32(body.data + 9);
    ByteView lab(body.data + 13, body.size - 13);
    return timetable_.push_window(slot, st, en, lab);
  }
  // approach arm: flag0 | route u32 | delay u16 | tag
  if (body.size < 7) return err(Status::Truncated, "approach");
  U32 route = read_u32(body.data + 1);
  U16 delay = read_u16(body.data + 5);
  ByteView tag(body.data + 7, body.size - 7);
  approach_->arm(&timers_, delay, route, tag);
  return ok();
}

Error InterlockSession::on_route_cancel(ByteView body) {
  // flag0: drop timetable slot u32; flag1: unused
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

Error InterlockSession::on_timer_tick(ByteView body) {
  U32 ticks = 1;
  if (body.size >= 2) ticks = read_u16(body.data);
  timers_.advance(ticks);
  return ok();
}

Error InterlockSession::on_layout_remap(ByteView body) {
  Error e = layout_.apply_remap(body);
  if (!e.ok()) return e;
  const CircuitLayout* row = layout_.find(circuit_.circuit_id());
  if (row && circuit_.circuit_id() != 0) {
    circuit_.note_layout_generation(layout_.generation());
    circuit_.truncate_storage(row->sample_count, row->sample_stride);
    // Sample with a high index to exercise stale stride after remap.
    if (row->sample_count > 0) {
      last_digest_ ^=
          circuit_.sample_at_offset(row->sample_count > 1 ? row->sample_count - 1
                                                          : 0);
    }
  }
  return ok();
}

Error InterlockSession::on_occupy(ByteView body) {
  // circuit_id u32 | stride u16 | count u16 | bitmap...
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
  // Seed layout row so remap can find it.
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
  return ok();
}

U8 InterlockSession::panel_digest() const {
  return last_digest_;
}

U8 InterlockSession::occupancy_digest() const {
  return circuit_.sample_at_offset(0);
}

U8 InterlockSession::timetable_digest(U32 now) const {
  return timetable_.walk_active_windows(now);
}

}  // namespace leverframe
