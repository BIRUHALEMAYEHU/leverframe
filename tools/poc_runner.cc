#include "leverframe/leverframe.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <vector>

static std::vector<leverframe::U8> read_all(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return std::vector<leverframe::U8>((std::istreambuf_iterator<char>(in)),
                                    std::istreambuf_iterator<char>());
}

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "usage: lf_poc_runner <poc.bin>\n";
    return 2;
  }
  auto buf = read_all(argv[1]);
  leverframe::InterlockSession session;
  auto e = session.ingest(leverframe::ByteView(buf.data(), buf.size()));
  std::cout << "status=" << static_cast<int>(e.code) << " digest="
            << static_cast<int>(session.panel_digest()) << "\n";
  // Extra probes matching harnesses.
  (void)session.describer().berth_label_at(1);
  (void)session.timetable_digest(1);
  (void)session.circuit().sample_at_offset(3);
  (void)session.approach().tag_first();
  return 0;
}
