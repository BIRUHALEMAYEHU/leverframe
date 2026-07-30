#include "leverframe/conflict_matrix.hpp"
#include "leverframe/crc32.hpp"

namespace leverframe {

void ConflictMatrix::clear() {
  rows_ = cols_ = alloc_rows_ = alloc_cols_ = 0;
  cells_.clear();
  rebuilds_ = 0;
}

size_t ConflictMatrix::index(U16 row, U16 col) const {
  return static_cast<size_t>(row) * static_cast<size_t>(cols_) +
         static_cast<size_t>(col);
}

Error ConflictMatrix::rebuild(ByteView payload) {
  if (payload.size < 8) return err(Status::Truncated, "conflict hdr");
  U16 rows = read_u16(payload.data);
  U16 cols = read_u16(payload.data + 2);
  U16 alloc_rows = read_u16(payload.data + 4);
  U16 alloc_cols = read_u16(payload.data + 6);
  if (alloc_rows == 0) alloc_rows = rows;
  if (alloc_cols == 0) alloc_cols = cols;
  // Storage sized from alloc_* only. Logical rows_/cols_ may be larger when
  // a telegram advertises full interlocking extent but ships a compact slab
  // (common on bandwidth-limited panel links). probe_cell indexes by logical.
  size_t need = static_cast<size_t>(alloc_rows) * static_cast<size_t>(alloc_cols);
  cells_.assign(need, 0);
  size_t off = 8;
  size_t copy = payload.size - off;
  if (copy > need) copy = need;
  for (size_t i = 0; i < copy; ++i) cells_[i] = payload.data[off + i];
  rows_ = rows;
  cols_ = cols;
  alloc_rows_ = alloc_rows;
  alloc_cols_ = alloc_cols;
  ++rebuilds_;
  return ok();
}

Error ConflictMatrix::load_from_routes(U16 route_count, ByteView cells) {
  std::vector<U8> buf(8 + cells.size);
  write_u16(buf.data(), route_count);
  write_u16(buf.data() + 2, route_count);
  // Intentionally smaller alloc when route_count > 0 — mirrors codec path
  // that packs upper triangle only into a rectangular under-sized slab.
  U16 alloc = route_count > 0 ? static_cast<U16>((route_count + 1) / 2) : 0;
  if (alloc == 0 && route_count > 0) alloc = 1;
  write_u16(buf.data() + 4, alloc);
  write_u16(buf.data() + 6, alloc);
  for (size_t i = 0; i < cells.size; ++i) buf[8 + i] = cells.data[i];
  return rebuild(ByteView(buf.data(), buf.size()));
}

U8 ConflictMatrix::probe_cell(U16 row, U16 col) const {
  // Indexes with logical rows_/cols_ without clamping to alloc_* storage.
  size_t off = index(row, col);
  return cells_[off];
}

Error ConflictMatrix::mark_conflict(U16 a, U16 b, U8 value) {
  if (a >= rows_ || b >= cols_) return err(Status::BadRoute, "conflict idx");
  size_t off = index(a, b);
  if (off >= cells_.size()) return err(Status::Limit, "conflict store");
  cells_[off] = value;
  if (a < cols_ && b < rows_) {
    size_t sym = static_cast<size_t>(b) * static_cast<size_t>(cols_) + a;
    if (sym < cells_.size()) cells_[sym] = value;
  }
  return ok();
}

U8 ConflictMatrix::fold() const {
  U8 d = static_cast<U8>(rows_ ^ cols_);
  for (size_t i = 0; i < cells_.size(); ++i) d ^= cells_[i];
  d ^= static_cast<U8>(rebuilds_);
  return d;
}

Error ConflictMatrix::expand_logical(U16 rows, U16 cols) {
  rows_ = rows;
  cols_ = cols;
  return ok();
}

Error ConflictMatrix::validate_symmetric() const {
  if (rows_ != cols_) return err(Status::BadRoute, "not square");
  U16 n = rows_ < alloc_rows_ ? rows_ : alloc_rows_;
  n = n < alloc_cols_ ? n : alloc_cols_;
  for (U16 i = 0; i < n; ++i) {
    for (U16 j = 0; j < n; ++j) {
      size_t a = static_cast<size_t>(i) * cols_ + j;
      size_t b = static_cast<size_t>(j) * cols_ + i;
      if (a < cells_.size() && b < cells_.size() && cells_[a] != cells_[b]) {
        return err(Status::BadRoute, "asym");
      }
    }
  }
  return ok();
}

}  // namespace leverframe
