cmake_minimum_required(VERSION 3.16)
project(leverframe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(LEVERFRAME_SOURCES
  src/timer_wheel.cc
  src/layout_table.cc
  src/track_circuit.cc
  src/train_describer.cc
  src/aspect_graph.cc
  src/approach_lock.cc
  src/point_machine.cc
  src/timetable_slot.cc
  src/telegram_codec.cc
  src/session.cc
  src/crc32.cc
  src/wire_validate.cc
  src/conflict_matrix.cc
  src/route_table.cc
  src/flank_protection.cc
  src/axle_counter.cc
  src/signal_head.cc
  src/block_section.cc
  src/level_crossing.cc
  src/overlap_calc.cc
  src/speed_restriction.cc
  src/indication_panel.cc
  src/event_journal.cc
  src/relay_ladder.cc
  src/subroute_table.cc
  src/track_locking.cc
  src/lamp_proving.cc
  src/balise_group.cc
  src/shunt_authority.cc
  src/releasing_point.cc
  src/section_prove.cc
  src/ground_frame.cc
  src/interlocking_rules.cc
  src/calling_on.cc
  src/token_block.cc
  src/yard_shunt.cc
  src/panel_button.cc
  src/route_request.cc
  src/aspect_prove.cc
  src/occupancy_merge.cc
  src/circuit_group.cc
  src/berth_stack.cc
  src/lock_bridge.cc
  src/aspect_bridge.cc
  src/journal_tap.cc
  src/crossing_gate.cc
)

add_library(leverframe ${LEVERFRAME_SOURCES})
target_include_directories(leverframe PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

option(LEVERFRAME_BUILD_FUZZERS "Build libFuzzer harnesses" ON)
option(LEVERFRAME_ENABLE_ASAN "Compile with AddressSanitizer" ON)

if(LEVERFRAME_ENABLE_ASAN)
  target_compile_options(leverframe PRIVATE -fsanitize=address -fno-omit-frame-pointer)
  target_link_options(leverframe PRIVATE -fsanitize=address)
endif()

if(LEVERFRAME_BUILD_FUZZERS)
  function(lf_fuzzer name)
    add_executable(${name} fuzz/${name}.cc)
    target_link_libraries(${name} PRIVATE leverframe)
    target_compile_options(${name} PRIVATE -fsanitize=address,fuzzer-no-link -fno-omit-frame-pointer)
    target_link_options(${name} PRIVATE -fsanitize=address,fuzzer)
  endfunction()

  lf_fuzzer(telegram_fuzzer)
  lf_fuzzer(route_interlock_fuzzer)
  lf_fuzzer(occupancy_fuzzer)
  lf_fuzzer(panel_replay_fuzzer)
endif()
