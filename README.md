# Leverframe

Leverframe is an offline solid-state railway interlocking simulator. It models
how a lever frame / SSI-style interlocking accepts panel and field telegrams,
updates track occupancy, route locking, signal aspects, and related station
equipment, then produces indication digests that a control panel or replay
tool can observe.

The library speaks a compact binary wire format (magic `LVFR`) used by the
bundled libFuzzer harnesses. Inputs are framed as short telegram batches so
fuzzers and integration tests can drive mixed traffic: occupancy changes,
route set/cancel, point commands, layout remaps, conflict tables, and panel
indication updates.

Build with CMake and Clang. Enable `LEVERFRAME_BUILD_FUZZERS` to compile the
four harnesses (`telegram_fuzzer`, `route_interlock_fuzzer`,
`occupancy_fuzzer`, `panel_replay_fuzzer`). AddressSanitizer is on by default
for local debugging builds.

This project is intended for research and tooling around interlocking message
handling, not as a certified signalling product. It ships under Apache-2.0.

## Build

```bash
cmake -S . -B build -DCMAKE_CXX_COMPILER=clang++ -DLEVERFRAME_BUILD_FUZZERS=ON
cmake --build build -j
```

## License

Apache-2.0
