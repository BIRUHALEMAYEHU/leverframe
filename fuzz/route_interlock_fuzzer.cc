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
  return 0;
}
