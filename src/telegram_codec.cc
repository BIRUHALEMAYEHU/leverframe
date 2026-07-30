#include "leverframe/telegram_codec.hpp"

namespace leverframe {

Error TelegramCodec::parse_frame(ByteView frame, std::vector<Telegram>* out) const {
  if (!out) return err(Status::BadTlv, "out");
  out->clear();
  if (frame.size < 8) return err(Status::Truncated, "frame");
  if (read_u32(frame.data) != kWireMagic) return err(Status::BadMagic, "magic");
  if (read_u16(frame.data + 4) != kVer) return err(Status::BadMagic, "ver");
  U16 count = read_u16(frame.data + 6);
  size_t off = 8;
  for (U16 i = 0; i < count; ++i) {
    if (frame.size < off + 4) return err(Status::Truncated, "hdr");
    Telegram t;
    t.kind = static_cast<MsgKind>(frame.data[off]);
    t.seq = read_u16(frame.data + off + 1);
    U8 blen = frame.data[off + 3];
    off += 4;
    if (frame.size < off + blen) return err(Status::Truncated, "body");
    t.body = ByteView(frame.data + off, blen);
    off += blen;
    out->push_back(t);
  }
  return ok();
}

Error TelegramCodec::encode_one(MsgKind kind, U16 seq, ByteView body,
                                std::vector<U8>* out) {
  if (!out) return err(Status::BadTlv, "out");
  if (body.size > 255) return err(Status::Limit, "body");
  out->resize(8 + 4 + body.size);
  write_u32(out->data(), kWireMagic);
  write_u16(out->data() + 4, kVer);
  write_u16(out->data() + 6, 1);
  (*out)[8] = static_cast<U8>(kind);
  write_u16(out->data() + 9, seq);
  (*out)[11] = static_cast<U8>(body.size);
  for (size_t i = 0; i < body.size; ++i) (*out)[12 + i] = body.data[i];
  return ok();
}

}  // namespace leverframe
