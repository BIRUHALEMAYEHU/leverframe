#pragma once
#include "leverframe/types.hpp"
#include <cstddef>

namespace leverframe {

U32 crc32_update(U32 crc, const U8* data, size_t n);
U32 crc32_bytes(const U8* data, size_t n);
U32 crc32_view(ByteView v);

}  // namespace leverframe
