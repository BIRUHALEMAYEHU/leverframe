#pragma once

#include "leverframe/approach_lock.hpp"
#include "leverframe/aspect_graph.hpp"
#include "leverframe/layout_table.hpp"
#include "leverframe/point_machine.hpp"
#include "leverframe/telegram_codec.hpp"
#include "leverframe/timer_wheel.hpp"
#include "leverframe/timetable_slot.hpp"
#include "leverframe/track_circuit.hpp"
#include "leverframe/train_describer.hpp"
#include "leverframe/types.hpp"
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

  // Digest helpers used by harnesses (and crash sites).
  U8 panel_digest() const;
  U8 occupancy_digest() const;
  U8 timetable_digest(U32 now) const;

  TrainDescriber& describer() { return describer_; }
  AspectGraph& aspects() { return aspects_; }
  ApproachLock& approach() { return *approach_; }
  PointMachine& points() { return points_; }
  TimetableSlot& timetable() { return timetable_; }
  TrackCircuit& circuit() { return circuit_; }
  LayoutTable& layout() { return layout_; }
  TimerWheel& timers() { return timers_; }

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

  TelegramCodec codec_;
  LayoutTable layout_;
  TrackCircuit circuit_;
  TrainDescriber describer_;
  AspectGraph aspects_;
  TimerWheel timers_;
  std::unique_ptr<ApproachLock> approach_;
  PointMachine points_;
  TimetableSlot timetable_;
  U8 last_digest_ = 0;
};

}  // namespace leverframe
