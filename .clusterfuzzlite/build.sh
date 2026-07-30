#!/bin/bash -eu
cd "$SRC/leverframe" || cd "$SRC"
mkdir -p build && cd build
cmake -DCMAKE_CXX_COMPILER=clang++ -DLEVERFRAME_BUILD_FUZZERS=ON ..
cmake --build . -j$(nproc)
cp telegram_fuzzer route_interlock_fuzzer occupancy_fuzzer panel_replay_fuzzer "$OUT"/
