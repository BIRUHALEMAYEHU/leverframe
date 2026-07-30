#pragma once

#include "leverframe/types.hpp"
#include <vector>

namespace leverframe {

struct PointCommand {
  U32 machine_id = 0;
  U16 outer_len = 0;
  U16 inner_claimed = 0;
  ByteView payload;
};

// Point machine TLV decoder. LF-D: inner length can lie past outer envelope.
class PointMachine {
 public:
  void clear();
  Error ingest_command(ByteView wire);
  // Decodes nested TLV using inner length without clamping to outer.
  Error decode_command_payload(const PointCommand& cmd, std::vector<U8>* out);
  const PointCommand& last() const { return last_; }

 private:
  PointCommand last_;
  std::vector<U8> scratch_;
};

}  // namespace leverframe
