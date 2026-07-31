#include "leverframe/leverframe.hpp"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  leverframe::InterlockSession session;
  (void)session.ingest(leverframe::ByteView(data, size));
  if (session.circuit().circuit_id() != 0) {
    (void)session.occupancy_digest();
    for (leverframe::U32 i = 0; i < 8; ++i) {
      (void)session.circuit().sample_at_offset(i);
    }
  }
  return 0;
}
