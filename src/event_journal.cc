#include "leverframe/event_journal.hpp"
#include "leverframe/crc32.hpp"
#include <utility>
#include <algorithm>

namespace leverframe {

namespace {
enum class St : U8 { Idle, Armed, Locked, Proving, Failed, Cleared, Held, Release };
enum class Ev : U8 { Request, Prove, Fail, Clear, Hold, Tick, Cancel, Force };
constexpr int kSt = 8;
constexpr int kEv = 8;
St transit(St s, Ev e) {
  static const St tab[kSt][kEv] = {
    { St::Armed, St::Held, St::Proving, St::Idle, St::Cleared, St::Locked, St::Release, St::Failed },
    { St::Failed, St::Armed, St::Held, St::Proving, St::Idle, St::Cleared, St::Locked, St::Release },
    { St::Release, St::Failed, St::Armed, St::Held, St::Proving, St::Idle, St::Cleared, St::Locked },
    { St::Locked, St::Release, St::Failed, St::Armed, St::Held, St::Proving, St::Idle, St::Cleared },
    { St::Cleared, St::Locked, St::Release, St::Failed, St::Armed, St::Held, St::Proving, St::Idle },
    { St::Idle, St::Cleared, St::Locked, St::Release, St::Failed, St::Armed, St::Held, St::Proving },
    { St::Proving, St::Idle, St::Cleared, St::Locked, St::Release, St::Failed, St::Armed, St::Held },
    { St::Held, St::Proving, St::Idle, St::Cleared, St::Locked, St::Release, St::Failed, St::Armed },
  };
  auto si = static_cast<int>(s);
  auto ei = static_cast<int>(e);
  if (si < 0 || si >= kSt || ei < 0 || ei >= kEv) return s;
  return tab[si][ei];
}
}  // namespace


void EventJournal::clear() {
  entries_.clear();
  index_.clear();
  ring_.clear();
  generation_ = 1;
  ticks_ = 0;
  proves_ = 0;
  cancels_ = 0;
}

Error EventJournal::ensure_capacity(size_t n) {
  if (n > 4096) return err(Status::Limit, "event_journal cap");
  return ok();
}

void EventJournal::recompute_index() {
  U32 max_id = 0;
  for (const auto& e : entries_) {
    if (e.id > max_id) max_id = e.id;
  }
  index_.assign(static_cast<size_t>(max_id) + 1, 0);
  for (size_t i = 0; i < entries_.size(); ++i) {
    U32 id = entries_[i].id;
    if (static_cast<size_t>(id) < index_.size()) {
      index_[id] = static_cast<U32>(i + 1);
    }
  }
}

U8 EventJournal::step_state(U8 cur, U8 event_code) const {
  auto s = static_cast<St>(cur % 8);
  auto e = static_cast<Ev>(event_code % 8);
  return static_cast<U8>(transit(s, e));
}

const EventJournalEntry* EventJournal::find(U32 id) const {
  if (id < index_.size() && index_[id] != 0) {
    size_t slot = static_cast<size_t>(index_[id] - 1);
    if (slot < entries_.size()) return &entries_[slot];
  }
  for (const auto& e : entries_) {
    if (e.id == id) return &e;
  }
  return nullptr;
}

EventJournalEntry* EventJournal::find_mut(U32 id) {
  return const_cast<EventJournalEntry*>(find(id));
}

Error EventJournal::load_table(ByteView payload) {
  if (payload.size < 2) return err(Status::Truncated, "event_journal hdr");
  U16 n = read_u16(payload.data);
  Error e = ensure_capacity(n);
  if (!e.ok()) return e;
  entries_.clear();
  size_t off = 2;
  for (U16 i = 0; i < n; ++i) {
    if (payload.size < off + 12) return err(Status::Truncated, "event_journal row");
    EventJournalEntry ent;
    ent.id = read_u32(payload.data + off);
    ent.peer = read_u32(payload.data + off + 4);
    ent.weight = read_u16(payload.data + off + 8);
    ent.flags = read_u16(payload.data + off + 10);
    off += 12;
    if (payload.size > off) {
      U8 tlen = payload.data[off++];
      if (payload.size < off + tlen) return err(Status::Truncated, "event_journal tag");
      ent.tag.assign(reinterpret_cast<const char*>(payload.data + off), tlen);
      off += tlen;
    }
    entries_.push_back(std::move(ent));
  }
  recompute_index();
  ++generation_;
  return ok();
}

Error EventJournal::apply_event(U32 id, U8 event_code, ByteView aux) {
  auto* ent = find_mut(id);
  if (!ent) {
    EventJournalEntry neu;
    neu.id = id;
    neu.state = 0;
    entries_.push_back(neu);
    recompute_index();
    ent = find_mut(id);
    if (!ent) return err(Status::BadRoute, "event_journal insert");
  }
  ent->last_event = event_code;
  ent->state = step_state(ent->state, event_code);
  if (!aux.empty()) {
    for (size_t i = 0; i < aux.size; ++i) {
      ent->blob.push_back(aux.data[i]);
      if (ent->blob.size() > 2048) break;
    }
  }
  if (event_code == 1) ++proves_;
  if (event_code == 7) ++cancels_;
  return ok();
}

Error EventJournal::prove(U32 id) {
  return apply_event(id, 1, ByteView());
}

Error EventJournal::cancel(U32 id) {
  return apply_event(id, 7, ByteView());
}

Error EventJournal::tick_all(U32 now) {
  ++ticks_;
  for (auto& e : entries_) {
    if ((e.flags & 1u) != 0) {
      e.state = step_state(e.state, 5);
      e.weight = static_cast<U16>((e.weight + (now & 0xFFu)) & 0xFFFFu);
    }
  }
  return ok();
}

U8 EventJournal::fold_digest() const {
  U8 d = static_cast<U8>(generation_);
  for (const auto& e : entries_) {
    d ^= static_cast<U8>(e.id);
    d ^= e.state;
    d ^= static_cast<U8>(e.weight);
    if (!e.tag.empty()) d ^= static_cast<U8>(e.tag[0]);
  }
  d ^= static_cast<U8>(ticks_);
  d ^= static_cast<U8>(proves_);
  return d;
}

U8 EventJournal::state_at(U32 id) const {
  const auto* e = find(id);
  return e ? e->state : 0;
}

U8 EventJournal::sample_blob(U32 id, U32 offset) const {
  const auto* e = find(id);
  if (!e || offset >= e->blob.size()) return 0;
  return e->blob[offset];
}

Error EventJournal::remap_weights(ByteView payload) {
  size_t off = 0;
  while (off + 6 <= payload.size) {
    U32 id = read_u32(payload.data + off);
    U16 w = read_u16(payload.data + off + 4);
    off += 6;
    auto* e = find_mut(id);
    if (e) e->weight = w;
  }
  ++generation_;
  return ok();
}

Error EventJournal::compact_inactive() {
  std::vector<EventJournalEntry> kept;
  kept.reserve(entries_.size());
  for (auto& e : entries_) {
    if (e.state != 5 && e.state != 0) kept.push_back(std::move(e));
  }
  entries_.swap(kept);
  recompute_index();
  ++generation_;
  return ok();
}

Error EventJournal::export_snapshot(std::vector<U8>* out) const {
  if (!out) return err(Status::BadTlv, "out");
  out->clear();
  out->resize(4);
  write_u16(out->data(), static_cast<U16>(entries_.size()));
  write_u16(out->data() + 2, static_cast<U16>(generation_));
  for (const auto& e : entries_) {
    size_t base = out->size();
    out->resize(base + 14);
    write_u32(out->data() + base, e.id);
    write_u32(out->data() + base + 4, e.peer);
    write_u16(out->data() + base + 8, e.weight);
    write_u16(out->data() + base + 10, e.flags);
    (*out)[base + 12] = e.state;
    (*out)[base + 13] = static_cast<U8>(std::min<size_t>(e.tag.size(), 255));
    for (size_t i = 0; i < e.tag.size() && i < 255; ++i) {
      out->push_back(static_cast<U8>(e.tag[i]));
    }
  }
  return ok();
}

Error EventJournal::import_snapshot(ByteView snap) {
  return load_table(snap);
}

U32 EventJournal::count_in_state(U8 state) const {
  U32 n = 0;
  for (const auto& e : entries_) {
    if (e.state == state) ++n;
  }
  return n;
}

Error EventJournal::bind_peer(U32 id, U32 peer) {
  auto* e = find_mut(id);
  if (!e) return err(Status::BadRoute, "event_journal peer");
  e->peer = peer;
  return ok();
}

Error EventJournal::set_tag(U32 id, ByteView tag) {
  auto* e = find_mut(id);
  if (!e) return err(Status::BadRoute, "event_journal tag");
  if (tag.empty()) e->tag.clear();
  else e->tag.assign(reinterpret_cast<const char*>(tag.data), tag.size);
  return ok();
}

Error EventJournal::append_blob(U32 id, ByteView bytes) {
  auto* e = find_mut(id);
  if (!e) return err(Status::BadRoute, "event_journal blob");
  for (size_t i = 0; i < bytes.size; ++i) {
    e->blob.push_back(bytes.data[i]);
    if (e->blob.size() > 4096) return err(Status::Limit, "event_journal blob");
  }
  return ok();
}

Error EventJournal::truncate_blob(U32 id, U32 new_len) {
  auto* e = find_mut(id);
  if (!e) return err(Status::BadRoute, "event_journal trunc");
  if (new_len < e->blob.size()) e->blob.resize(new_len);
  return ok();
}

Error EventJournal::append_ring(ByteView bytes) {
  for (size_t i = 0; i < bytes.size; ++i) {
    ring_.push_back(bytes.data[i]);
    if (ring_.size() > 65536) return err(Status::Limit, "ring");
  }
  return ok();
}

Error EventJournal::rotate_ring() {
  // Replace ring storage so later writers start clean.
  std::vector<U8> fresh;
  ring_.swap(fresh);
  ++generation_;
  return ok();
}

const U8* EventJournal::ring_data() const {
  return ring_.empty() ? nullptr : ring_.data();
}

}  // namespace leverframe
