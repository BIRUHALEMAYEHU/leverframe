# Leverframe

Solid-state railway interlocking / lever-frame simulator (`LVFR` wire format).

## Build

```bash
cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++ -DLEVERFRAME_BUILD_FUZZERS=ON
cmake --build build -j
```

## Fuzzers

- `telegram_fuzzer` — wire decode + session ingest
- `route_interlock_fuzzer` — routes, approach locks, timetable, conflict matrix
- `occupancy_fuzzer` — track circuits + layout remap
- `panel_replay_fuzzer` — train describer + aspect cascade

## License

Apache-2.0
