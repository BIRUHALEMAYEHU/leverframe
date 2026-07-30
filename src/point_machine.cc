#include "leverframe/point_machine.hpp"

namespace leverframe {

void PointMachine::clear() {
  last_ = {};
  scratch_.clear();
}

Error PointMachine::ingest_command(ByteView wire) {
  // Wire: machine_id u32 | outer_len u16 | inner_claimed u16 | payload[outer_len]
  if (wire.size < 8) return err(Status::Truncated, "point hdr");
  last_.machine_id = read_u32(wire.data);
  last_.outer_len = read_u16(wire.data + 4);
  last_.inner_claimed = read_u16(wire.data + 6);
  if (wire.size < 8u + last_.outer_len) return err(Status::Truncated, "point body");
  last_.payload = ByteView(wire.data + 8, last_.outer_len);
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

}  // namespace leverframe
