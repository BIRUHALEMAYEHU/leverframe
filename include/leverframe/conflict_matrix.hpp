#pragma once
#include "leverframe/types.hpp"
#include <vector>

namespace leverframe {

// Route-route conflict interlocking matrix.
class ConflictMatrix {
 public:
  void clear();
  // payload: rows u16 | cols u16 | alloc_rows u16 | alloc_cols u16 | cells...
  // Logical dims (rows/cols) drive probe_cell; alloc_* sizes storage.
  Error rebuild(ByteView payload);
  Error load_from_routes(U16 route_count, ByteView cells);
  U8 probe_cell(U16 row, U16 col) const;
  Error mark_conflict(U16 a, U16 b, U8 value);
  U16 rows() const { return rows_; }
  U16 cols() const { return cols_; }
  U16 alloc_rows() const { return alloc_rows_; }
  U16 alloc_cols() const { return alloc_cols_; }
  size_t storage_size() const { return cells_.size(); }
  U8 fold() const;
  Error expand_logical(U16 rows, U16 cols);
  Error validate_symmetric() const;

 private:
  size_t index(U16 row, U16 col) const;

  U16 rows_ = 0;
  U16 cols_ = 0;
  U16 alloc_rows_ = 0;
  U16 alloc_cols_ = 0;
  std::vector<U8> cells_;
  U32 rebuilds_ = 0;
};

}  // namespace leverframe
