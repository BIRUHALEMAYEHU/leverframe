#pragma once
#include "leverframe/types.hpp"
#include <vector>

namespace leverframe {

struct WireLimits {
  U32 max_msgs = 64;
  U32 max_body = 255;
  U32 max_routes = 256;
  U32 max_circuits = 512;
  U32 max_matrix_cells = 65536;
};

class WireValidate {
 public:
  void set_limits(const WireLimits& lim) { lim_ = lim; }
  const WireLimits& limits() const { return lim_; }
  Error check_frame_header(ByteView frame) const;
  Error check_msg_count(U16 count) const;
  Error check_body_len(U8 len) const;
  Error check_route_count(U16 n) const;
  Error check_circuit_count(U16 n) const;
  Error check_matrix_dims(U16 rows, U16 cols) const;
  Error audit_frame(ByteView frame, bool soft, std::vector<U8>* issue_codes) const;

 private:
  WireLimits lim_;
};

}  // namespace leverframe
