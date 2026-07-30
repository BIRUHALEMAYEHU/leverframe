#pragma once

#include "leverframe/approach_lock.hpp"
#include "leverframe/aspect_bridge.hpp"
#include "leverframe/aspect_graph.hpp"
#include "leverframe/aspect_prove.hpp"
#include "leverframe/axle_counter.hpp"
#include "leverframe/balise_group.hpp"
#include "leverframe/berth_stack.hpp"
#include "leverframe/block_section.hpp"
#include "leverframe/calling_on.hpp"
#include "leverframe/circuit_group.hpp"
#include "leverframe/conflict_matrix.hpp"
#include "leverframe/crc32.hpp"
#include "leverframe/crossing_gate.hpp"
#include "leverframe/event_journal.hpp"
#include "leverframe/flank_protection.hpp"
#include "leverframe/ground_frame.hpp"
#include "leverframe/indication_panel.hpp"
#include "leverframe/interlocking_rules.hpp"
#include "leverframe/journal_tap.hpp"
#include "leverframe/lamp_proving.hpp"
#include "leverframe/layout_table.hpp"
#include "leverframe/level_crossing.hpp"
#include "leverframe/lock_bridge.hpp"
#include "leverframe/occupancy_merge.hpp"
#include "leverframe/overlap_calc.hpp"
#include "leverframe/panel_button.hpp"
#include "leverframe/point_machine.hpp"
#include "leverframe/relay_ladder.hpp"
#include "leverframe/releasing_point.hpp"
#include "leverframe/route_request.hpp"
#include "leverframe/route_table.hpp"
#include "leverframe/section_prove.hpp"
#include "leverframe/shunt_authority.hpp"
#include "leverframe/signal_head.hpp"
#include "leverframe/speed_restriction.hpp"
#include "leverframe/subroute_table.hpp"
#include "leverframe/telegram_codec.hpp"
#include "leverframe/timer_wheel.hpp"
#include "leverframe/timetable_slot.hpp"
#include "leverframe/token_block.hpp"
#include "leverframe/track_circuit.hpp"
#include "leverframe/track_locking.hpp"
#include "leverframe/train_describer.hpp"
#include "leverframe/types.hpp"
#include "leverframe/wire_validate.hpp"
#include "leverframe/yard_shunt.hpp"
#include <memory>
#include <vector>

namespace leverframe {

// Solid-state interlocking session — single entry for harnesses.
class InterlockSession {
 public:
  InterlockSession();
  ~InterlockSession();

  void reset();
  Error ingest(ByteView frame);

  U8 panel_digest() const;
  U8 occupancy_digest() const;
  U8 timetable_digest(U32 now) const;
  U8 conflict_digest() const;

  TrainDescriber& describer() { return describer_; }
  AspectGraph& aspects() { return aspects_; }
  ApproachLock& approach() { return *approach_; }
  PointMachine& points() { return points_; }
  TimetableSlot& timetable() { return timetable_; }
  TrackCircuit& circuit() { return circuit_; }
  LayoutTable& layout() { return layout_; }
  TimerWheel& timers() { return timers_; }
  ConflictMatrix& conflicts() { return conflicts_; }
  RouteTable& routes() { return routes_; }
  FlankProtection& flanks() { return flanks_; }
  AxleCounter& axles() { return axles_; }
  SignalHead& signals() { return signals_; }
  RelayLadder& relays() { return relays_; }
  EventJournal& journal() { return journal_; }
  InterlockingRules& rules() { return rules_; }
  LockBridge& lock_bridge() { return lock_bridge_; }
  AspectBridge& aspect_bridge() { return aspect_bridge_; }
  JournalTap& journal_tap() { return journal_tap_; }
  CrossingGate& crossing_gate() { return crossing_gate_; }
  TrackLocking& locking() { return locking_; }
  BaliseGroup& balises() { return balises_; }

 private:
  Error dispatch(const Telegram& t);
  Error on_layout_remap(ByteView body);
  Error on_occupy(ByteView body);
  Error on_clear(ByteView body);
  Error on_aspect(ByteView body);
  Error on_point(ByteView body);
  Error on_route_set(ByteView body);
  Error on_route_cancel(ByteView body);
  Error on_emergency(ByteView body);
  Error on_timer_tick(ByteView body);
  Error on_describer_bind(ByteView body);
  Error on_conflict_load(ByteView body);
  Error on_flank_set(ByteView body);
  Error on_axle_delta(ByteView body);
  Error on_signal_cmd(ByteView body);
  Error on_crossing_cmd(ByteView body);
  Error on_panel_indic(ByteView body);
  Error on_relay_eval(ByteView body);
  Error on_journal_append(ByteView body);
  Error on_route_table_load(ByteView body);
  Error on_rules_load(ByteView body);
  Error on_lock_bridge_arm(ByteView body);
  Error on_aspect_bind(ByteView body);
  Error on_journal_tap_attach(ByteView body);
  Error on_gate_bind(ByteView body);
  Error on_aspect_sample(ByteView body);
  Error on_journal_rotate(ByteView body);
  Error on_signal_trim(ByteView body);

  TelegramCodec codec_;
  WireValidate validator_;
  LayoutTable layout_;
  TrackCircuit circuit_;
  TrainDescriber describer_;
  AspectGraph aspects_;
  TimerWheel timers_;
  std::unique_ptr<ApproachLock> approach_;
  PointMachine points_;
  TimetableSlot timetable_;
  ConflictMatrix conflicts_;
  RouteTable routes_;
  FlankProtection flanks_;
  AxleCounter axles_;
  SignalHead signals_;
  BlockSection blocks_;
  LevelCrossing crossings_;
  OverlapCalc overlaps_;
  SpeedRestriction speeds_;
  IndicationPanel panel_;
  EventJournal journal_;
  RelayLadder relays_;
  SubrouteTable subroutes_;
  TrackLocking locking_;
  LampProving lamps_;
  BaliseGroup balises_;
  ShuntAuthority shunts_;
  ReleasingPoint releasing_;
  SectionProve section_prove_;
  GroundFrame ground_;
  InterlockingRules rules_;
  CallingOn calling_on_;
  TokenBlock tokens_;
  YardShunt yard_;
  PanelButton buttons_;
  RouteRequest requests_;
  AspectProve aspect_prove_;
  OccupancyMerge occ_merge_;
  CircuitGroup circuit_group_;
  BerthStack berth_stack_;
  LockBridge lock_bridge_;
  AspectBridge aspect_bridge_;
  JournalTap journal_tap_;
  CrossingGate crossing_gate_;
  U8 last_digest_ = 0;
};

}  // namespace leverframe
