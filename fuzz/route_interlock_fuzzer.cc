#include "leverframe/leverframe.hpp"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  leverframe::InterlockSession session;
  (void)session.ingest(leverframe::ByteView(data, size));
  (void)session.timetable_digest(0);
  (void)session.approach().tag_first();
  (void)session.conflict_digest();
  (void)session.routes().fold_digest();
  (void)session.flanks().fold_digest();
  (void)session.aspect_bridge().endpoint_lamp_byte(session.signals());
  (void)session.journal_tap().replay_ring_byte(0);
  (void)session.crossing_gate().index_at(0);
  return 0;
}
