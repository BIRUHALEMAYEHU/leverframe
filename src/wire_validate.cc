#include "leverframe/wire_validate.hpp"
#include "leverframe/crc32.hpp"

namespace leverframe {

Error WireValidate::check_frame_header(ByteView frame) const {
  if (frame.size < 8) return err(Status::Truncated, "frame hdr");
  if (read_u32(frame.data) != kWireMagic) return err(Status::BadMagic, "magic");
  if (read_u16(frame.data + 4) != kVer) return err(Status::BadMagic, "ver");
  return ok();
}

Error WireValidate::check_msg_count(U16 count) const {
  if (count > lim_.max_msgs) return err(Status::Limit, "msg count");
  return ok();
}

Error WireValidate::check_body_len(U8 len) const {
  if (len > lim_.max_body) return err(Status::Limit, "body");
  return ok();
}

Error WireValidate::check_route_count(U16 n) const {
  if (n > lim_.max_routes) return err(Status::Limit, "routes");
  return ok();
}

Error WireValidate::check_circuit_count(U16 n) const {
  if (n > lim_.max_circuits) return err(Status::Limit, "circuits");
  return ok();
}

Error WireValidate::check_matrix_dims(U16 rows, U16 cols) const {
  U32 cells = static_cast<U32>(rows) * static_cast<U32>(cols);
  if (cells > lim_.max_matrix_cells) return err(Status::Limit, "matrix");
  return ok();
}

Error WireValidate::audit_frame(ByteView frame, bool soft,
                                std::vector<U8>* issue_codes) const {
  if (issue_codes) issue_codes->clear();
  Error e = check_frame_header(frame);
  if (!e.ok()) {
    if (!soft) return e;
    if (issue_codes) issue_codes->push_back(1);
  }
  if (frame.size < 8) return soft ? ok() : err(Status::Truncated, "short");
  U16 count = read_u16(frame.data + 6);
  e = check_msg_count(count);
  if (!e.ok()) {
    if (!soft) return e;
    if (issue_codes) issue_codes->push_back(2);
  }
  size_t off = 8;
  for (U16 i = 0; i < count; ++i) {
    if (frame.size < off + 4) {
      if (!soft) return err(Status::Truncated, "msg hdr");
      if (issue_codes) issue_codes->push_back(3);
      break;
    }
    U8 blen = frame.data[off + 3];
    e = check_body_len(blen);
    if (!e.ok()) {
      if (!soft) return e;
      if (issue_codes) issue_codes->push_back(4);
    }
    off += 4;
    if (frame.size < off + blen) {
      if (!soft) return err(Status::Truncated, "msg body");
      if (issue_codes) issue_codes->push_back(5);
      break;
    }
    off += blen;
  }
  if (off < frame.size && issue_codes) issue_codes->push_back(6);
  return ok();
}

}  // namespace leverframe
