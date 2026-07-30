#include "leverframe/leverframe.hpp"

#include <cstddef>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  leverframe::InterlockSession session;
  (void)session.ingest(leverframe::ByteView(data, size));
  for (leverframe::U32 id = 0; id < 4; ++id) {
    (void)session.describer().berth_label_at(id);
  }
  (void)session.aspects().peek(0);
  return 0;
}
